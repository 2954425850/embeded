const { handleCmdAck } = require('./commander');

// In-memory state snapshot
const state = {
  temperature: null,
  water: null,
  gas: null,
  pressure: null,
  mode: null,
  motorA: null,
  motorB: null,
  target: null,
  seconds: null,
  pumpOn: false,
  ts: null,
};

// Latest dispense state
const dispenseState = {
  curWeight: 0,
  targetWeight: 0,
  state: 0,
};

// Latest runtime fields (from reactor/runtime)
const latestRuntime = { mode: 0, motorA: 0, motorB: 0, target: 0 };
// Latest timer (from reactor/timer)
let latestTimer = 0;
// Latest pump command
let latestPump = false;

function getState() { return { ...state }; }
function getDispenseState() { return { ...dispenseState }; }
function getLatestRuntime() { return { ...latestRuntime }; }
function getLatestTimer() { return latestTimer; }
function getLatestPump() { return latestPump; }
function setLatestPump(v) { latestPump = v; }

function createHandlers(wsManager, dataWriter, experimentService) {
  return {
    'reactor/temperature': (topic, message) => {
      const msg = JSON.parse(message);
      state.temperature = msg.temperature;
      state.ts = msg.ts;
      wsManager.broadcast('temperature', msg);
      if (dataWriter) dataWriter.onTemperature(msg.temperature);
    },

    'reactor/status': (topic, message) => {
      const msg = JSON.parse(message);
      state.water = msg.water;
      state.gas = msg.gas;
      state.pressure = msg.pressure;
      state.ts = msg.ts;
      wsManager.broadcast('status', msg);
      if (dataWriter) dataWriter.onStatus(msg);
    },

    'reactor/runtime': (topic, message) => {
      const msg = JSON.parse(message);
      state.mode = msg.mode;
      state.motorA = msg.motorA;
      state.motorB = msg.motorB;
      state.target = msg.target;
      state.ts = msg.ts;
      latestRuntime.mode = msg.mode;
      latestRuntime.motorA = msg.motorA;
      latestRuntime.motorB = msg.motorB;
      latestRuntime.target = msg.target;
      wsManager.broadcast('runtime', msg);
      if (dataWriter) dataWriter.onRuntime(msg);
    },

    'reactor/timer': (topic, message) => {
      const msg = JSON.parse(message);
      state.seconds = msg.seconds;
      state.ts = msg.ts;
      latestTimer = msg.seconds;
      if (dataWriter) msg.energyWh = dataWriter.getEnergyWh();
      wsManager.broadcast('timer', msg);
    },

    'reactor/alarm': async (topic, message) => {
      const msg = JSON.parse(message);
      state.ts = msg.ts;
      wsManager.broadcast('alarm', { alarmType: msg.type, value: msg.value, ts: msg.ts });
      if (experimentService) await experimentService.onAlarm(msg);
    },

    'reactor/cmd_ack': (topic, message) => {
      handleCmdAck(message);
    },

    'reactor/dispense_status': (topic, message) => {
      const msg = JSON.parse(message);
      dispenseState.curWeight = msg.curWeight;
      dispenseState.targetWeight = msg.targetWeight;
      dispenseState.state = msg.state;
      wsManager.broadcast('dispense_status', msg);
    },
  };
}

module.exports = { createHandlers, getState, getDispenseState, getLatestRuntime, getLatestTimer, getLatestPump, setLatestPump };
