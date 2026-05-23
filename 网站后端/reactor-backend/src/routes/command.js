const { Router } = require('express');
const { validate } = require('../middleware/validate');
const commander = require('../mqtt/commander');

function createCommandRouter() {
  const router = Router();

  router.post('/target-temp', validate('targetTemp'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/target_temp', { value: req.body.value });
      res.json({ ok: true, cmdResult: 'sent' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/motor-a', validate('motorGear'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/motor_a', { gear: req.body.gear },
        { expectAck: true, maxRetries: 1, timeoutMs: 1000 });
      res.json({ ok: true, cmdResult: 'acked' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/motor-b', validate('motorGear'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/motor_b', { gear: req.body.gear },
        { expectAck: true, maxRetries: 1, timeoutMs: 1000 });
      res.json({ ok: true, cmdResult: 'acked' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/mode', validate('mode'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/mode', { mode: req.body.mode });
      res.json({ ok: true, cmdResult: 'sent' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/pump', validate('pump'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/pump', { on: req.body.on });
      res.json({ ok: true, cmdResult: 'sent' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/alarm-threshold', validate('alarmThreshold'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/alarm_th', { waterLow: req.body.waterLow, gasHigh: req.body.gasHigh });
      res.json({ ok: true, cmdResult: 'sent' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/emergency-stop', async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/emergency_stop', { stop: true }, { expectAck: true, maxRetries: 3, timeoutMs: 2000 });
      res.json({ ok: true, cmdResult: 'acked' });
    } catch (err) {
      if (err.message.includes('timeout')) {
        return res.json({ ok: false, cmdResult: 'timeout', warning: '命令可能未送达' });
      }
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/emergency-recover', async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/emergency_recover', { recover: true }, { expectAck: true, maxRetries: 2, timeoutMs: 2000 });
      res.json({ ok: true, cmdResult: 'acked' });
    } catch (err) {
      if (err.message.includes('timeout')) {
        return res.json({ ok: false, cmdResult: 'timeout', warning: '命令可能未送达' });
      }
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/dispense-start', validate('dispenseStart'), async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/dispense_start', { targetWeight: req.body.targetWeight });
      res.json({ ok: true, cmdResult: 'sent' });
    } catch (err) {
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  router.post('/dispense-stop', async (req, res) => {
    try {
      await commander.sendCommand('reactor/cmd/dispense_stop', {}, { expectAck: true, maxRetries: 2, timeoutMs: 2000 });
      res.json({ ok: true, cmdResult: 'acked' });
    } catch (err) {
      if (err.message.includes('timeout')) {
        return res.json({ ok: false, cmdResult: 'timeout', warning: '命令可能未送达' });
      }
      res.json({ ok: false, cmdResult: 'failed', error: err.message });
    }
  });

  return router;
}

module.exports = createCommandRouter;
