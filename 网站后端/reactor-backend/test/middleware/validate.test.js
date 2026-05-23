const { describe, it } = require('node:test');
const assert = require('node:assert/strict');
const { schemas } = require('../../src/middleware/validate');

describe('validate schemas', () => {
  it('startExperiment accepts valid body', () => {
    const errors = schemas.startExperiment({
      name: 'test', targetTemp: 85, mode: 0, motorA: 50, motorB: 25,
      waterAlarmLow: 30, gasAlarmHigh: 200, feedTarget: 500,
    });
    assert.equal(errors.length, 0);
  });

  it('startExperiment rejects blank name', () => {
    const errors = schemas.startExperiment({
      name: '  ', targetTemp: 85, mode: 0, motorA: 50, motorB: 25,
      waterAlarmLow: 30, gasAlarmHigh: 200,
    });
    assert.ok(errors.some((e) => e.includes('name')));
  });

  it('startExperiment rejects invalid motor gear', () => {
    const errors = schemas.startExperiment({
      name: 'test', targetTemp: 85, mode: 0, motorA: 30, motorB: 25,
      waterAlarmLow: 30, gasAlarmHigh: 200,
    });
    assert.ok(errors.some((e) => e.includes('motorA')));
  });

  it('targetTemp rejects out of range', () => {
    assert.ok(schemas.targetTemp({ value: 0 }).length > 0);
    assert.ok(schemas.targetTemp({ value: 201 }).length > 0);
    assert.equal(schemas.targetTemp({ value: 85 }).length, 0);
  });

  it('motorGear rejects invalid values', () => {
    assert.ok(schemas.motorGear({ gear: 30 }).length > 0);
    assert.equal(schemas.motorGear({ gear: 100 }).length, 0);
  });

  it('patchBatch rejects invalid status', () => {
    assert.ok(schemas.patchBatch({ status: 'running' }).length > 0);
    assert.equal(schemas.patchBatch({ status: 'stopped' }).length, 0);
  });
});
