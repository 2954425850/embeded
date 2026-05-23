const { describe, it, before, after } = require('node:test');
const assert = require('node:assert/strict');
const pool = require('../../src/db/pool');
const q = require('../../src/db/queries');

describe('queries', () => {
  let testBatchId;

  after(async () => {
    if (testBatchId) {
      await pool.execute('DELETE FROM sensor_data WHERE experiment_id = ?', [testBatchId]);
      await pool.execute('DELETE FROM experiments WHERE id = ?', [testBatchId]);
    }
    await pool.end();
  });

  it('insertExperiment creates a pending_start record', async () => {
    testBatchId = await q.insertExperiment({
      name: 'test-batch', targetTemp: 85, heatingMode: 0,
      motorAGear: 50, motorBGear: 25, waterAlarmLow: 30, gasAlarmHigh: 200, feedTarget: 500,
    });
    assert.ok(testBatchId > 0);
    const exp = await q.findExperimentById(testBatchId);
    assert.equal(exp.status, 'pending_start');
    assert.equal(exp.name, 'test-batch');
  });

  it('updateExperimentStatus changes status', async () => {
    await q.updateExperimentStatus(testBatchId, 'running', { startedAt: new Date() });
    const exp = await q.findExperimentById(testBatchId);
    assert.equal(exp.status, 'running');
    assert.ok(exp.started_at);
  });

  it('insertSensorData and querySensorData round-trip', async () => {
    const now = new Date();
    await q.insertSensorData(testBatchId, {
      ts: now, temperature: 83.2, waterLevel: 45, gasConcentration: 0.12,
      pressure: 101.3, heatingMode: 0, targetTemp: 85, motorAGear: 50, motorBGear: 25, pumpOn: false,
    });
    const rows = await q.querySensorData(testBatchId, now.getTime() - 1000, now.getTime() + 1000, 500);
    assert.ok(rows.length >= 1);
    assert.equal(rows[0].experiment_id, testBatchId);
  });

  it('softDeleteBatch marks deleted=true', async () => {
    await q.softDeleteBatch(testBatchId);
    const exp = await q.findExperimentById(testBatchId);
    assert.equal(exp.deleted, 1);
    await pool.execute('UPDATE experiments SET deleted = FALSE WHERE id = ?', [testBatchId]);
  });
});
