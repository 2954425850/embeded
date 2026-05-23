const db = require('../db/queries');
const commander = require('../mqtt/commander');
const { getLatestTimer } = require('../mqtt/handlers');

let startingLock = false;

class ExperimentService {
  constructor(wsManager, dataWriter) {
    this.wsManager = wsManager;
    this.dataWriter = dataWriter;
  }

  async start(body) {
    if (startingLock) return { error: 409, message: '已有实验在启动中' };
    startingLock = true;

    let conn;
    try {
      const pool = require('../db/pool');
      conn = await pool.getConnection();
      await conn.beginTransaction();

      const active = await db.lockActiveExperiments(conn);
      if (active.length > 0) {
        await conn.rollback();
        return { error: 409, message: '已有实验在运行中' };
      }

      let batchId;
      try {
        batchId = await db.insertExperiment({
          name: body.name,
          targetTemp: body.targetTemp,
          heatingMode: body.mode,
          motorAGear: body.motorA,
          motorBGear: body.motorB,
          waterAlarmLow: body.waterAlarmLow,
          gasAlarmHigh: body.gasAlarmHigh,
          feedTarget: body.feedTarget,
        }, conn);
        await conn.commit();
      } catch (dbErr) {
        await conn.rollback();
        throw dbErr;
      }

      try {
        await commander.sendCommand('reactor/cmd/start_experiment', { start: true }, { expectAck: true, maxRetries: 2, timeoutMs: 3000 });
      } catch (err) {
        await db.updateExperimentStatus(batchId, 'start_failed');
        await db.insertOperationLog({ experimentId: batchId, action: 'start', result: 'timeout', errorMsg: err.message });
        this.wsManager.broadcast('experiment', { status: 'start_failed', batchId });
        return { error: 502, message: '启动命令 ack 超时', batchId };
      }

      await db.updateExperimentStatus(batchId, 'running', { startedAt: new Date() });
      this.dataWriter.setExperimentId(batchId);
      commander.setExperimentId(batchId);

      const cmdResults = {};
      const paramCmds = [
        ['reactor/cmd/target_temp', { value: body.targetTemp }, 'target_temp'],
        ['reactor/cmd/motor_a', { gear: body.motorA }, 'motor_a'],
        ['reactor/cmd/motor_b', { gear: body.motorB }, 'motor_b', 200],
        ['reactor/cmd/alarm_th', { waterLow: body.waterAlarmLow, gasHigh: body.gasAlarmHigh }, 'alarm_th'],
        ['reactor/cmd/mode', { mode: body.mode }, 'mode'],
      ];

      for (const [topic, payload, name, delayMs] of paramCmds) {
        try {
          await commander.sendCommand(topic, payload, { expectAck: false });
          cmdResults[name] = 'sent';
        } catch {
          cmdResults[name] = 'failed';
        }
        if (delayMs) {
          await new Promise(resolve => setTimeout(resolve, delayMs));
        }
      }

      this.wsManager.broadcast('experiment', { status: 'running', batchId });
      return { batchId, status: 'started', cmdResults };
    } finally {
      startingLock = false;
      if (conn) conn.release();
    }
  }

  async stop() {
    const active = await db.findActiveExperiment();
    if (!active || active.status !== 'running') {
      return { error: 409, message: '没有运行中的实验' };
    }

    let cmdResult;
    try {
      await commander.sendCommand('reactor/cmd/stop_experiment', { stop: true }, { expectAck: true, maxRetries: 3, timeoutMs: 2000 });
      cmdResult = 'acked';
    } catch {
      cmdResult = 'timeout';
    }

    const stoppedAt = new Date();
    const duration = getLatestTimer();
    const energy = this.dataWriter.getEnergyWh();

    await db.updateExperimentStatus(active.id, 'stopped', { stoppedAt, durationSeconds: duration, energyWh: energy });
    this.dataWriter.flush();
    this.dataWriter.reset();
    commander.setExperimentId(null);

    await db.insertOperationLog({ experimentId: active.id, action: 'stop', result: cmdResult });

    this.wsManager.broadcast('experiment', { status: 'stopped', batchId: active.id });

    if (cmdResult === 'timeout') {
      this.wsManager.broadcast('cmd_failed', { cmd: 'stop_experiment', reason: 'ack_timeout' });
      return { batchId: active.id, status: 'stopped', cmdResult: 'timeout', warning: '停止命令 ack 超时，实验已标记停止。若传感器数据仍在上报，请检查硬件状态' };
    }

    return { batchId: active.id, status: 'stopped', cmdResult };
  }

  async onAlarm(alarmMsg) {
    const active = await db.findActiveExperiment();
    const expId = active ? active.id : null;

    await db.insertAlarm({
      experimentId: expId || 0,
      alarmType: alarmMsg.type,
      alarmValue: alarmMsg.value,
      threshold: 0,
      ts: alarmMsg.ts,
    });

    if (!active || active.status !== 'running') return;

    await db.updateExperimentStatus(active.id, 'alarm_pending');
    this.wsManager.broadcast('experiment', { status: 'alarm_pending', batchId: active.id, alarmType: alarmMsg.type, value: alarmMsg.value });

    let cmdResult;
    try {
      await commander.sendCommand('reactor/cmd/stop_experiment', { stop: true }, { expectAck: true, maxRetries: 3, timeoutMs: 2000 });
      cmdResult = 'acked';
    } catch {
      cmdResult = 'timeout';
    }

    const stoppedAt = new Date();
    const duration = getLatestTimer();
    const energy = this.dataWriter.getEnergyWh();

    if (cmdResult === 'acked') {
      await db.updateExperimentStatus(active.id, 'alarm_stopped', { stoppedAt, durationSeconds: duration, energyWh: energy });
      this.wsManager.broadcast('experiment', { status: 'alarm_stopped', batchId: active.id });
    } else {
      this.dataWriter.flush();
      this.wsManager.broadcast('cmd_failed', { cmd: 'stop_experiment', reason: 'ack_timeout' });
    }

    this.dataWriter.flush();
    this.dataWriter.reset();
    commander.setExperimentId(null);
  }

  async getCurrent() {
    return db.getExperimentCurrent();
  }

  async recoverPendingStarts() {
    const count = await db.recoverPendingStarts();
    if (count > 0) console.log(`Recovered ${count} pending_start experiments to start_failed`);
  }
}

module.exports = ExperimentService;
