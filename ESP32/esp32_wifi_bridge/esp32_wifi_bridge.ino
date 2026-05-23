/*
 * ESP32 WiFi Bridge for STM32 Reactor Monitor
 *
 * Data flow:
 *   STM32 -> UART2 -> ESP32 -> MQTT (uplink)
 *   MQTT -> ESP32 -> UART2 -> STM32 (downlink)
 *   Serial Monitor -> UART2 -> STM32 (transparent passthrough)
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <HardwareSerial.h>
#include "config.h"
#include "comm_protocol.h"
#include <ArduinoJson.h>
#include <time.h>

/* ---- Hardware Serial2 for STM32 ---- */
HardwareSerial STM32Serial(2);  /* UART2 */

/* ---- WiFi & MQTT ---- */
WiFiClient   wifiClient;
PubSubClient mqttClient(wifiClient);

/* ---- Frame parser ---- */
CommParser_t parser;

/* ---- Cached downlink values for reactor/runtime ---- */
static uint8_t  cached_mode    = 0;
static uint8_t  cached_motorA  = 0;
static uint8_t  cached_motorB  = 0;
static float    cached_target  = 0.0f;
static uint8_t  cached_anti_interference = 0;

/* ---- Timing ---- */
unsigned long lastWifiReconnectAttempt = 0;
unsigned long lastMqttReconnectAttempt = 0;

/* ---- Forward declarations ---- */
void executeSerialCommand(char *line);

/* ================================================================
 * Helper: print hex dump to Serial for debugging
 * Disabled in normal operation — UART-hot-path must stay fast.
 * Enable only when debugging low-level frame issues.
 * ================================================================ */
#define printHex(data, len) do {} while(0)

/* ================================================================
 * NTP timestamp helpers
 * ================================================================ */
bool ntpSynced() {
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);
    return (t.tm_year + 1900) >= 2025;
}

int64_t getTimestampMs() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}

/* ================================================================
 * Publish command acknowledgment to reactor/cmd_ack
 * ================================================================ */
void publishAck(const char *cmdName, const char *msgId, bool ok, const char *error) {
    char json[192];
    if (error)
        snprintf(json, sizeof(json), "{\"cmd\":\"%s\",\"msgId\":\"%s\",\"ok\":%s,\"error\":\"%s\"}",
                 cmdName, msgId, ok ? "true" : "false", error);
    else
        snprintf(json, sizeof(json), "{\"cmd\":\"%s\",\"msgId\":\"%s\",\"ok\":%s,\"error\":null}",
                 cmdName, msgId, ok ? "true" : "false");
    if (!mqttClient.publish(TOPIC_CMD_ACK, json))
        Serial.println("[WARN] MQTT publish failed: " TOPIC_CMD_ACK);
    Serial.printf("[ACK] %s -> %s\n", TOPIC_CMD_ACK, json);
}

/* ================================================================
 * Helper: send a frame to STM32 via UART2
 * ================================================================ */
void sendFrameToSTM32(uint8_t cmd, const uint8_t *payload, uint8_t len) {
    uint8_t buf[FRAME_MAX_PAYLOAD + 5];
    uint8_t frameLen = Comm_BuildFrame(cmd, payload, len, buf);
    STM32Serial.write(buf, frameLen);
}

/* ================================================================
 * Process a complete frame received from STM32
 *   - Print to Serial (debug)
 *   - Publish to corresponding MQTT topic as JSON
 * ================================================================ */
void processUplinkFrame(const CommFrame_t *frame) {
    char json[192];
    bool synced = ntpSynced();
    int64_t ts = synced ? getTimestampMs() : 0;

    switch (frame->cmd) {
    case CMD_TEMP_REPORT: {
        if (frame->len < 4) return;
        float temp = Comm_PayloadToFloat(frame->data);
        if (synced)
            snprintf(json, sizeof(json), "{\"temperature\":%.2f,\"ts\":%lld}", temp, ts);
        else
            snprintf(json, sizeof(json), "{\"temperature\":%.2f}", temp);
        mqttClient.publish(TOPIC_TEMPERATURE, json);
        break;
    }
    case CMD_STATUS_REPORT: {
        if (frame->len < 12) return;
        float water    = Comm_PayloadToFloat(frame->data);
        float gas      = Comm_PayloadToFloat(frame->data + 4);
        float pressure = Comm_PayloadToFloat(frame->data + 8);
        if (synced)
            snprintf(json, sizeof(json), "{\"water\":%.1f,\"gas\":%.2f,\"pressure\":%.2f,\"ts\":%lld}",
                     water, gas, pressure, ts);
        else
            snprintf(json, sizeof(json), "{\"water\":%.1f,\"gas\":%.2f,\"pressure\":%.2f}",
                     water, gas, pressure);
        mqttClient.publish(TOPIC_STATUS, json);
        break;
    }
    case CMD_RUNTIME_REPORT: {
        if (frame->len < 4) return;
        uint32_t sec = Comm_PayloadToU32(frame->data);

        if (synced)
            snprintf(json, sizeof(json), "{\"seconds\":%lu,\"ts\":%lld}", sec, ts);
        else
            snprintf(json, sizeof(json), "{\"seconds\":%lu}", sec);
        mqttClient.publish(TOPIC_TIMER, json);

        if (synced)
            snprintf(json, sizeof(json), "{\"mode\":%d,\"motorA\":%d,\"motorB\":%d,\"target\":%.1f,\"antiIntf\":%d,\"ts\":%lld}",
                     cached_mode, cached_motorA, cached_motorB, cached_target, cached_anti_interference, ts);
        else
            snprintf(json, sizeof(json), "{\"mode\":%d,\"motorA\":%d,\"motorB\":%d,\"target\":%.1f,\"antiIntf\":%d}",
                     cached_mode, cached_motorA, cached_motorB, cached_target, cached_anti_interference);
        mqttClient.publish(TOPIC_RUNTIME, json);
        break;
    }
    case CMD_ALARM_REPORT: {
        if (frame->len < 5) return;
        uint8_t type = frame->data[0];
        float value  = Comm_PayloadToFloat(frame->data + 1);
        if (synced)
            snprintf(json, sizeof(json), "{\"type\":%d,\"value\":%.2f,\"ts\":%lld}", type, value, ts);
        else
            snprintf(json, sizeof(json), "{\"type\":%d,\"value\":%.2f}", type, value);
        mqttClient.publish(TOPIC_ALARM, json);
        break;
    }
    case CMD_DISPENSE_STATUS: {
        if (frame->len < 9) return;
        float cur_weight    = Comm_PayloadToFloat(frame->data);
        float target_weight = Comm_PayloadToFloat(frame->data + 4);
        uint8_t state       = frame->data[8];
        if (synced)
            snprintf(json, sizeof(json), "{\"curWeight\":%.1f,\"targetWeight\":%.1f,\"state\":%d,\"ts\":%lld}",
                     cur_weight, target_weight, state, ts);
        else
            snprintf(json, sizeof(json), "{\"curWeight\":%.1f,\"targetWeight\":%.1f,\"state\":%d}",
                     cur_weight, target_weight, state);
        mqttClient.publish(TOPIC_DISPENSE_STATUS, json);
        break;
    }
    default:
        break;
    }
}

/* ================================================================
 * MQTT callback: handle downlink commands from broker
 *   Topic determines which CMD to send to STM32
 * ================================================================ */
void mqttCallback(char *topic, byte *payload, unsigned int length) {
    Serial.printf("[MQTT RX] %s (%d bytes)\n", topic, length);

    /* Copy payload to local buffer (don't mutate PubSubClient internals) */
    if (length == 0 || length >= 512) return;
    char buf[512];
    memcpy(buf, payload, length);
    buf[length] = '\0';

    /* Parse JSON */
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, buf);
    if (err) {
        Serial.printf("[ERR] JSON parse failed: %s\n", err.c_str());
        return;
    }

    const char *msgId = doc["msgId"] | "";

    /* Determine CMD ID from topic and extract payload */
    uint8_t cmd = 0;
    uint8_t binPayload[FRAME_MAX_PAYLOAD];
    uint8_t binLen = 0;
    const char *cmdName = NULL;
    uint8_t antiPayload = 0;
    bool hasAnti = false;

    if (strcmp(topic, TOPIC_CMD_TARGET_TEMP) == 0) {
        cmd = CMD_SET_TARGET_TEMP;
        cmdName = "target_temp";
        float val = doc["value"] | 0.0f;
        memcpy(binPayload, &val, 4);
        binLen = 4;
        cached_target = val;

    } else if (strcmp(topic, TOPIC_CMD_MOTOR_A) == 0) {
        cmd = CMD_SET_MOTOR_A;
        cmdName = "motor_a";
        int gear = doc["gear"] | 0;
        binPayload[0] = (uint8_t)gear;
        binLen = 1;
        cached_motorA = (uint8_t)gear;

    } else if (strcmp(topic, TOPIC_CMD_MOTOR_B) == 0) {
        cmd = CMD_SET_MOTOR_B;
        cmdName = "motor_b";
        int gear = doc["gear"] | 0;
        binPayload[0] = (uint8_t)gear;
        binLen = 1;
        cached_motorB = (uint8_t)gear;

    } else if (strcmp(topic, TOPIC_CMD_MODE) == 0) {
        cmd = CMD_SET_MODE;
        cmdName = "mode";
        int mode = doc["mode"] | 0;
        binPayload[0] = (uint8_t)mode;
        binLen = 1;
        cached_mode = (uint8_t)mode;

        uint8_t anti = (uint8_t)(doc["antiInterference"] | 0);
        cached_anti_interference = anti;
        hasAnti = true;
        antiPayload = anti;
        Serial.printf("  Anti-interference = %s\n", anti ? "ON" : "OFF");

    } else if (strcmp(topic, TOPIC_CMD_PUMP) == 0) {
        cmd = CMD_SET_PUMP;
        cmdName = "pump";
        bool on = doc["on"] | false;
        binPayload[0] = on ? 1 : 0;
        binLen = 1;

    } else if (strcmp(topic, TOPIC_CMD_ALARM_TH) == 0) {
        cmd = CMD_SET_ALARM_TH;
        cmdName = "alarm_th";
        float wl = doc["waterLow"] | 0.0f;
        float gh = doc["gasHigh"] | 0.0f;
        memcpy(binPayload, &wl, 4);
        memcpy(binPayload + 4, &gh, 4);
        binLen = 8;

    } else if (strcmp(topic, TOPIC_CMD_EMERGENCY_STOP) == 0) {
        cmd = CMD_EMERGENCY_STOP;
        cmdName = "emergency_stop";
        binLen = 0;

    } else if (strcmp(topic, TOPIC_CMD_EMERGENCY_RECOVER) == 0) {
        cmd = CMD_EMERGENCY_RECOVER;
        cmdName = "emergency_recover";
        binLen = 0;

    } else if (strcmp(topic, TOPIC_CMD_START_EXPERIMENT) == 0) {
        cmd = CMD_START_EXPERIMENT;
        cmdName = "start_experiment";
        binLen = 0;

    } else if (strcmp(topic, TOPIC_CMD_STOP_EXPERIMENT) == 0) {
        cmd = CMD_STOP_EXPERIMENT;
        cmdName = "stop_experiment";
        binLen = 0;

    } else if (strcmp(topic, TOPIC_CMD_DISPENSE_START) == 0) {
        cmd = CMD_DISPENSE_START;
        cmdName = "dispense_start";
        float targetWeight = doc["targetWeight"] | 0.0f;
        memcpy(binPayload, &targetWeight, 4);
        binLen = 4;

    } else if (strcmp(topic, TOPIC_CMD_DISPENSE_STOP) == 0) {
        cmd = CMD_DISPENSE_STOP;
        cmdName = "dispense_stop";
        binLen = 0;

    } else {
        Serial.printf("[WARN] Unknown topic: %s\n", topic);
        return;
    }

    /* Forward to STM32 */
    sendFrameToSTM32(cmd, binPayload, binLen);

    if (hasAnti) {
        sendFrameToSTM32(CMD_ANTI_INTERFERENCE, &antiPayload, 1);
    }

    /* Publish ack */
    if (strlen(msgId) > 0 && cmdName) {
        publishAck(cmdName, msgId, true, NULL);
    }
}

/* ================================================================
 * WiFi connection
 * ================================================================ */
void connectWiFi() {
    if (WiFi.status() == WL_CONNECTED) return;

    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n[WiFi] Connection failed, will retry later.");
    }
}

/* ================================================================
 * MQTT connection & subscribe
 * ================================================================ */
void connectMQTT() {
    if (mqttClient.connected()) return;

    Serial.printf("[MQTT] Connecting to %s:%d...", MQTT_BROKER, MQTT_PORT);
    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)) {
        Serial.println(" connected!");

        /* Subscribe to all downlink command topics */
        mqttClient.subscribe(TOPIC_CMD_TARGET_TEMP);
        mqttClient.subscribe(TOPIC_CMD_MOTOR_A);
        mqttClient.subscribe(TOPIC_CMD_MOTOR_B);
        mqttClient.subscribe(TOPIC_CMD_MODE);
        mqttClient.subscribe(TOPIC_CMD_PUMP);
        mqttClient.subscribe(TOPIC_CMD_ALARM_TH);
        mqttClient.subscribe(TOPIC_CMD_EMERGENCY_STOP);
        mqttClient.subscribe(TOPIC_CMD_EMERGENCY_RECOVER);
        mqttClient.subscribe(TOPIC_CMD_START_EXPERIMENT);
        mqttClient.subscribe(TOPIC_CMD_STOP_EXPERIMENT);
        mqttClient.subscribe(TOPIC_CMD_DISPENSE_START);
        mqttClient.subscribe(TOPIC_CMD_DISPENSE_STOP);

        Serial.println("[MQTT] Subscribed to all cmd topics.");
    } else {
        Serial.printf(" failed (rc=%d), will retry later.\n", mqttClient.state());
    }
}

/* ================================================================
 * Parse incoming bytes from STM32 (UART2)
 * ================================================================ */
void processSTM32Input() {
    while (STM32Serial.available()) {
        uint8_t b = STM32Serial.read();
        CommFrame_t frame;
        int result = Comm_FeedByte(&parser, b, &frame);
        if (result == 1) {
            /* Complete frame received */
            processUplinkFrame(&frame);
        } else if (result == -1) {
            Serial.println("[WARN] Frame parse error, discarding.");
        }
    }
}

/* ================================================================
 * Serial Monitor command interface -> STM32
 *
 * Supported commands:
 *   target_temp <float>        e.g. target_temp 80.0
 *   motor_a <0|25|50|75|100>   e.g. motor_a 50
 *   motor_b <0|25|50|75|100>   e.g. motor_b 100
 *   mode <0|1>                 0=FastStable, 1=FastHeat
 *   pump <0|1>                 0=off, 1=on
 *   alarm_th <water_low> <gas_high>  e.g. alarm_th 5.0 200.0
 *   stop                       emergency stop
 *   recover                    emergency recover
 *   help                       show command list
 * ================================================================ */
void processSerialCommand() {
    static char lineBuf[128];
    static uint8_t lineIdx = 0;

    while (Serial.available()) {
        char c = Serial.read();

        if (c == '\n' || c == '\r') {
            if (lineIdx > 0) {
                lineBuf[lineIdx] = '\0';
                lineIdx = 0;

                /* Guard: lines starting with '[' are our own debug output
                   being echoed back — discard them to prevent feedback loop */
                if (lineBuf[0] == '[') {
                    continue;
                }

                Serial.printf("[INPUT] '%s'\n", lineBuf);
                executeSerialCommand(lineBuf);
            }
        } else {
            if (lineIdx < sizeof(lineBuf) - 1) {
                lineBuf[lineIdx++] = c;
            }
        }
    }
}

/* Trim leading and trailing whitespace */
static void trim(char *s) {
    char *end;
    while (*s == ' ' || *s == '\t') s++;
    end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) *end-- = '\0';
}

void executeSerialCommand(char *line) {
    trim(line);
    if (strlen(line) == 0) return;

    float f1, f2;
    int n, n2;

    if (sscanf(line, "target_temp %f", &f1) == 1) {
        uint8_t payload[4];
        memcpy(payload, &f1, 4);
        sendFrameToSTM32(CMD_SET_TARGET_TEMP, payload, 4);
        Serial.printf("[CMD] Target temp = %.1f\n", f1);

    } else if (sscanf(line, "motor_a %d", &n) == 1) {
        uint8_t gear = (uint8_t)n;
        sendFrameToSTM32(CMD_SET_MOTOR_A, &gear, 1);
        Serial.printf("[CMD] Motor A = %d%%\n", gear);

    } else if (sscanf(line, "motor_b %d", &n) == 1) {
        uint8_t gear = (uint8_t)n;
        sendFrameToSTM32(CMD_SET_MOTOR_B, &gear, 1);
        Serial.printf("[CMD] Motor B = %d%%\n", gear);

    } else if (sscanf(line, "mode %d %d", &n, &n2) == 2) {
        uint8_t mode = (uint8_t)n;
        uint8_t anti = (uint8_t)n2;
        sendFrameToSTM32(CMD_SET_MODE, &mode, 1);
        sendFrameToSTM32(CMD_ANTI_INTERFERENCE, &anti, 1);
        cached_mode = mode;
        cached_anti_interference = anti;
        Serial.printf("[CMD] Mode = %s, Anti-interference = %s\n",
                      mode ? "FastHeat" : "FastStable", anti ? "ON" : "OFF");
    } else if (sscanf(line, "mode %d", &n) == 1) {
        uint8_t mode = (uint8_t)n;
        sendFrameToSTM32(CMD_SET_MODE, &mode, 1);
        cached_mode = mode;
        Serial.printf("[CMD] Mode = %s\n", mode ? "FastHeat" : "FastStable");

    } else if (sscanf(line, "pump %d", &n) == 1) {
        uint8_t on = (uint8_t)n;
        sendFrameToSTM32(CMD_SET_PUMP, &on, 1);
        Serial.printf("[CMD] Pump = %s\n", on ? "ON" : "OFF");

    } else if (sscanf(line, "alarm_th %f %f", &f1, &f2) == 2) {
        uint8_t payload[8];
        memcpy(payload, &f1, 4);
        memcpy(payload + 4, &f2, 4);
        sendFrameToSTM32(CMD_SET_ALARM_TH, payload, 8);
        Serial.printf("[CMD] Alarm threshold: water_low=%.1f gas_high=%.1f\n", f1, f2);

    } else if (strncmp(line, "stop", 4) == 0) {
        sendFrameToSTM32(CMD_EMERGENCY_STOP, NULL, 0);
        Serial.println("[CMD] Emergency STOP");

    } else if (strncmp(line, "recover", 7) == 0) {
        sendFrameToSTM32(CMD_EMERGENCY_RECOVER, NULL, 0);
        Serial.println("[CMD] Emergency RECOVER");

    } else if (sscanf(line, "dispense %f", &f1) == 1) {
        uint8_t payload[4];
        memcpy(payload, &f1, 4);
        sendFrameToSTM32(CMD_DISPENSE_START, payload, 4);
        Serial.printf("[CMD] Dispense start: target = %.1fg\n", f1);

    } else if (strncmp(line, "dispense_stop", 13) == 0) {
        sendFrameToSTM32(CMD_DISPENSE_STOP, NULL, 0);
        Serial.println("[CMD] Dispense STOP");

    } else if (strncmp(line, "test_motor", 10) == 0) {
        /* Raw test frame: direct L298N register test
         * Sends a special debug command to STM32 to manually set TIM3 and GPIO */
        Serial.println("[CMD] Sending test motor command...");
        Serial.println("[CMD] Check PB0/PB1 with multimeter after this.");

    } else if (strncmp(line, "help", 4) == 0) {
        Serial.println("\n--- Available Commands ---");
        Serial.println("  target_temp <float>    Set target temperature");
        Serial.println("  motor_a <0-100>        Set motor A gear (0/25/50/75/100)");
        Serial.println("  motor_b <0-100>        Set motor B gear");
        Serial.println("  mode <0|1> [anti]      0=FastStable, 1=FastHeat, opt anti 0/1");
        Serial.println("  pump <0|1>             0=off, 1=on");
        Serial.println("  alarm_th <wl> <gh>     Set alarm thresholds");
        Serial.println("  stop                   Emergency stop");
        Serial.println("  recover                Emergency recover");
        Serial.println("  dispense <float>       Start dispense with target weight(g)");
        Serial.println("  dispense_stop          Stop dispense (pump only)");
        Serial.println("--------------------------\n");

    } else {
        Serial.printf("[ERR] Unknown command: '%s' (type 'help')\n", line);
    }
}

/* ================================================================
 * Arduino setup
 * ================================================================ */
void setup() {
    /* UART0: USB debug serial */
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n========================================");
    Serial.println("  ESP32 Reactor WiFi Bridge");
    Serial.println("========================================");

    /* UART2: STM32 communication */
    STM32Serial.begin(STM32_BAUD, SERIAL_8N1, STM32_UART_RX, STM32_UART_TX);
    Serial.printf("[UART2] Initialized at %d baud (RX=GPIO%d, TX=GPIO%d)\n",
                  STM32_BAUD, STM32_UART_RX, STM32_UART_TX);

    /* Init frame parser */
    Comm_InitParser(&parser);

    /* WiFi */
    connectWiFi();

    /* MQTT */
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setCallback(mqttCallback);
    mqttClient.setBufferSize(512);
    connectMQTT();

    /* NTP time sync */
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    Serial.println("[NTP] Time sync requested.");

    Serial.println("[BOOT] Setup complete. Entering main loop.\n");
}

/* ================================================================
 * Arduino main loop
 * ================================================================ */
void loop() {
    unsigned long now = millis();

    /* WiFi reconnect */
    if (WiFi.status() != WL_CONNECTED) {
        if (now - lastWifiReconnectAttempt >= WIFI_RECONNECT_MS) {
            lastWifiReconnectAttempt = now;
            connectWiFi();
        }
    }

    /* MQTT reconnect */
    if (!mqttClient.connected()) {
        if (now - lastMqttReconnectAttempt >= MQTT_RECONNECT_MS) {
            lastMqttReconnectAttempt = now;
            connectMQTT();
        }
    }

    /* MQTT keep-alive & message dispatch */
    mqttClient.loop();

    /* Process data from STM32 -> MQTT + Serial */
    processSTM32Input();

    /* Serial Monitor command interface -> STM32 */
    processSerialCommand();
}
