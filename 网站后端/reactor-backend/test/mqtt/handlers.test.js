const { describe, it } = require('node:test');
const assert = require('node:assert/strict');
const { createHandlers, getState, getLatestRuntime, getLatestTimer } = require('../../src/mqtt/handlers');

// Mock wsManager
function mockWs() {
  const broadcasts = [];
  return {
    broadcast: (type, data) => broadcasts.push({ type, data }),
    broadcasts,
  };
}

describe('handlers', () => {
  it('temperature handler updates state and broadcasts', () => {
    const ws = mockWs();
    const handlers = createHandlers(ws, null, null);
    handlers['reactor/temperature']('reactor/temperature', JSON.stringify({ temperature: 83.2, ts: 1000 }));
    const s = getState();
    assert.equal(s.temperature, 83.2);
    assert.equal(ws.broadcasts.length, 1);
    assert.equal(ws.broadcasts[0].type, 'temperature');
  });

  it('status handler updates state', () => {
    const ws = mockWs();
    const handlers = createHandlers(ws, null, null);
    handlers['reactor/status']('reactor/status', JSON.stringify({ water: 45, gas: 0.12, pressure: 101.3, ts: 2000 }));
    const s = getState();
    assert.equal(s.water, 45);
    assert.equal(s.gas, 0.12);
  });

  it('runtime handler updates latestRuntime', () => {
    const ws = mockWs();
    const handlers = createHandlers(ws, null, null);
    handlers['reactor/runtime']('reactor/runtime', JSON.stringify({ mode: 1, motorA: 75, motorB: 50, target: 90, ts: 3000 }));
    const r = getLatestRuntime();
    assert.equal(r.mode, 1);
    assert.equal(r.motorA, 75);
  });

  it('timer handler updates latestTimer', () => {
    const ws = mockWs();
    const handlers = createHandlers(ws, null, null);
    handlers['reactor/timer']('reactor/timer', JSON.stringify({ seconds: 1234, ts: 4000 }));
    assert.equal(getLatestTimer(), 1234);
  });
});
