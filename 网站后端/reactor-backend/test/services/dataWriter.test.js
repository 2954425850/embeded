const { describe, it, beforeEach } = require('node:test');
const assert = require('node:assert/strict');

// Mock DB queries
const originalQueries = require.resolve('../../src/db/queries');
const insertedRows = [];
require.cache[originalQueries] = {
  id: originalQueries, filename: originalQueries, loaded: true,
  exports: {
    insertSensorData: async (expId, row) => { insertedRows.push({ expId, ...row }); },
    findActiveExperiment: async () => null,
  },
};

const DataWriter = require('../../src/services/dataWriter');

describe('DataWriter', () => {
  let dw;

  beforeEach(() => {
    dw = new DataWriter();
    insertedRows.length = 0;
  });

  it('buffers temperatures and writes on status', async () => {
    dw.setExperimentId(1);
    dw.onTemperature(80);
    dw.onTemperature(82);
    dw.onStatus({ water: 45, gas: 0.1, pressure: 101, ts: Date.now() });

    await new Promise((r) => setTimeout(r, 10));
    assert.equal(insertedRows.length, 1);
    assert.equal(insertedRows[0].temperature, 81); // average of 80, 82
  });

  it('does not write when no experimentId', () => {
    dw.onTemperature(80);
    dw.onStatus({ water: 45, gas: 0.1, pressure: 101, ts: Date.now() });
    assert.equal(insertedRows.length, 0);
  });

  it('energy accumulates across writes', async () => {
    dw.setExperimentId(1);
    dw.onTemperature(80);
    dw.onStatus({ water: 45, gas: 0.1, pressure: 101, ts: Date.now() });
    await new Promise((r) => setTimeout(r, 10));

    dw.onTemperature(82);
    dw.onStatus({ water: 45, gas: 0.1, pressure: 101, ts: Date.now() + 1500 });
    await new Promise((r) => setTimeout(r, 10));

    assert.ok(dw.getEnergyWh() > 0);
  });
});
