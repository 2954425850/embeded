const { describe, it, beforeEach } = require('node:test');
const assert = require('node:assert/strict');
const EventEmitter = require('events');

// Mock the queries module to avoid DB calls
const originalQueries = require.resolve('../../src/db/queries');
require.cache[originalQueries] = {
  id: originalQueries, filename: originalQueries, loaded: true,
  exports: { insertOperationLog: async () => {} },
};

const commander = require('../../src/mqtt/commander');

function createMockMqtt() {
  const ee = new EventEmitter();
  ee.publish = (topic, msg, opts, cb) => { if (cb) cb(null); };
  return ee;
}

describe('commander', () => {
  beforeEach(() => {
    commander.setMqttClient(createMockMqtt());
    commander.setExperimentId(1);
  });

  it('fire-and-forget resolves immediately', async () => {
    const result = await commander.sendCommand('reactor/cmd/target_temp', { value: 85 });
    assert.equal(result.sent, true);
    assert.equal(result.ack, null);
  });

  it('ack command resolves when ack arrives', async () => {
    const mockMqtt = createMockMqtt();
    commander.setMqttClient(mockMqtt);

    let capturedMsgId;
    mockMqtt.publish = (topic, msg, opts, cb) => {
      const parsed = JSON.parse(msg);
      capturedMsgId = parsed.msgId;
      if (cb) cb(null);
    };

    const p = commander.sendCommand('reactor/cmd/start_experiment', { start: true }, { expectAck: true, maxRetries: 0, timeoutMs: 2000 });

    setTimeout(() => {
      commander.handleCmdAck(JSON.stringify({ cmd: 'start_experiment', msgId: capturedMsgId, ok: true, error: null }));
    }, 50);

    const result = await p;
    assert.equal(result.ack, true);
  });

  it('ack timeout rejects after retries exhausted', async () => {
    const mockMqtt = createMockMqtt();
    mockMqtt.publish = (topic, msg, opts, cb) => { if (cb) cb(null); };
    commander.setMqttClient(mockMqtt);

    await assert.rejects(
      () => commander.sendCommand('reactor/cmd/stop_experiment', { stop: true }, { expectAck: true, maxRetries: 0, timeoutMs: 100 }),
      /ack timeout/
    );
  });
});
