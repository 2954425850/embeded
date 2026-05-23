const crypto = require('crypto');
const { insertOperationLog } = require('../db/queries');

let mqttClient = null;
let experimentId = null;

const pendingCommands = new Map();

function setMqttClient(client) { mqttClient = client; }
function setExperimentId(id) { experimentId = id; }

function logOperation(topic, payload, result, errorMsg, retryCount) {
  insertOperationLog({
    experimentId,
    action: topic.split('/').pop(),
    valueJson: payload,
    result,
    errorMsg: errorMsg || null,
    retryCount: retryCount || 0,
  }).catch((err) => console.error('logOperation failed:', err.message));
}

function sendCommand(topic, payload, { qos = 1, expectAck = false, maxRetries = 0, timeoutMs = 2000 } = {}) {
  const msgId = crypto.randomUUID().slice(0, 8);
  const fullPayload = JSON.stringify({ ...payload, msgId });

  return new Promise((resolve, reject) => {
    if (!mqttClient) return reject(new Error('MQTT not connected'));

    if (!expectAck) {
      mqttClient.publish(topic, fullPayload, { qos }, (err) => {
        if (err) { logOperation(topic, payload, 'failed'); return reject(err); }
        logOperation(topic, payload, 'ok');
        resolve({ sent: true, ack: null });
      });
      return;
    }

    let retries = 0;
    let currentAttemptId = 0;

    function attempt() {
      const thisAttemptId = ++currentAttemptId;
      const timer = setTimeout(() => {
        const entry = pendingCommands.get(msgId);
        if (!entry || entry.settled) return;
        if (entry.attemptId !== thisAttemptId) return;

        if (retries < maxRetries) {
          retries++;
          logOperation(topic, payload, 'retry', null, retries);
          attempt();
        } else {
          entry.settled = true;
          pendingCommands.delete(msgId);
          logOperation(topic, payload, 'timeout');
          reject(new Error(`Command ${topic} ack timeout after ${maxRetries + 1} attempts`));
        }
      }, timeoutMs);

      pendingCommands.set(msgId, { resolve, reject, timer, settled: false, attemptId: thisAttemptId });

      mqttClient.publish(topic, fullPayload, { qos }, (err) => {
        if (err) {
          const entry = pendingCommands.get(msgId);
          if (entry && !entry.settled && entry.attemptId === thisAttemptId) {
            entry.settled = true;
            clearTimeout(timer);
            pendingCommands.delete(msgId);
            logOperation(topic, payload, 'failed');
            reject(err);
          }
        }
      });
    }

    attempt();
  });
}

function handleCmdAck(msg) {
  let parsed;
  try { parsed = JSON.parse(msg); } catch { return; }
  const { cmd, msgId, ok, error } = parsed;
  const pending = pendingCommands.get(msgId);
  if (!pending || pending.settled) return;

  pending.settled = true;
  clearTimeout(pending.timer);
  pendingCommands.delete(msgId);

  if (ok) {
    logOperation(`ack/${cmd}`, {}, 'acked');
    pending.resolve({ sent: true, ack: true });
  } else {
    logOperation(`ack/${cmd}`, {}, 'nack', error);
    pending.reject(new Error(`Command ${cmd} nack: ${error}`));
  }
}

module.exports = { sendCommand, handleCmdAck, setMqttClient, setExperimentId };
