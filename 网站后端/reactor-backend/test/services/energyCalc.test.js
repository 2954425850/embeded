const { describe, it } = require('node:test');
const assert = require('node:assert/strict');
const { calcDuty, calcEnergyIncrement, MIN_DUTY } = require('../../src/services/energyCalc');

describe('energyCalc', () => {
  it('duty is MIN_DUTY when target is 0 or null', () => {
    assert.equal(calcDuty(0, 50), MIN_DUTY);
    assert.equal(calcDuty(null, 50), MIN_DUTY);
  });

  it('duty scales with temperature difference', () => {
    const duty = calcDuty(100, 50);
    assert.ok(duty > MIN_DUTY);
    assert.ok(duty <= 1.0);
  });

  it('duty is capped at 1.0', () => {
    const duty = calcDuty(10, 200);
    assert.equal(duty, 1.0);
  });

  it('energy increment is positive', () => {
    const e = calcEnergyIncrement(85, 80, 1.5);
    assert.ok(e > 0);
  });
});
