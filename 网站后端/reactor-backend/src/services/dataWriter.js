const { insertSensorData, findActiveExperiment } = require('../db/queries');
const { getState, getLatestRuntime, getLatestTimer, getLatestPump } = require('../mqtt/handlers');
const DownsampleBuffer = require('../utils/downsample');
const { calcEnergyIncrement } = require('./energyCalc');

class DataWriter {
  constructor() {
    this.tempBuffer = new DownsampleBuffer();
    this.lastWriteTime = null;
    this.experimentId = null;
    this.energyWh = 0;
  }

  setExperimentId(id) { this.experimentId = id; this.energyWh = 0; }
  getEnergyWh() { return this.energyWh; }

  onTemperature(temp) {
    this.tempBuffer.add(temp);
  }

  onStatus(statusMsg) {
    if (!this.experimentId) return;
    this._writeRow(statusMsg.ts);
  }

  onRuntime(runtimeMsg) {
    // Runtime just updates in-memory state (handled by handlers.js)
  }

  _writeRow(ts) {
    const temp = this.tempBuffer.flush();
    if (temp === null && !ts) return;

    const st = getState();
    const rt = getLatestRuntime();
    const now = ts ? new Date(ts) : new Date();

    const row = {
      ts: now,
      temperature: temp !== null ? temp : st.temperature,
      waterLevel: st.water,
      gasConcentration: st.gas,
      pressure: st.pressure,
      heatingMode: rt.mode,
      targetTemp: rt.target,
      motorAGear: rt.motorA,
      motorBGear: rt.motorB,
      pumpOn: getLatestPump(),
    };

    if (this.lastWriteTime) {
      const interval = (now - this.lastWriteTime) / 1000;
      this.energyWh += calcEnergyIncrement(row.targetTemp, row.temperature || 0, interval);
    }
    this.lastWriteTime = now;

    insertSensorData(this.experimentId, row).catch((err) => {
      console.error('sensor_data insert failed:', err.message);
    });
  }

  flush() {
    if (!this.experimentId) return;
    const temp = this.tempBuffer.peek();
    if (temp !== null) {
      this._writeRow(Date.now());
    }
  }

  reset() {
    this.experimentId = null;
    this.energyWh = 0;
    this.lastWriteTime = null;
    this.tempBuffer.flush();
  }
}

module.exports = DataWriter;
