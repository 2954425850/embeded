const { Router } = require('express');
const { validate } = require('../middleware/validate');
const db = require('../db/queries');

function createHistoryRouter() {
  const router = Router();

  router.get('/batches', async (req, res) => {
    try {
      const limit = parseInt(req.query.limit, 10) || 20;
      const offset = parseInt(req.query.offset, 10) || 0;
      const batches = await db.listBatches({ limit, offset });
      const total = await db.countBatches();
      const data = batches.map(formatBatch);
      res.json({ data, total, limit, offset });
    } catch (err) {
      console.error('GET /history/batches error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/batches/:id', async (req, res) => {
    try {
      const exp = await db.findExperimentById(parseInt(req.params.id, 10));
      if (!exp) return res.status(404).json({ error: 'Batch not found' });
      res.json(formatBatch(exp));
    } catch (err) {
      console.error('GET /history/batches/:id error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/batches/:id/data', async (req, res) => {
    try {
      const id = parseInt(req.params.id, 10);
      const startTime = parseInt(req.query.startTime, 10) || 0;
      const endTime = parseInt(req.query.endTime, 10) || Date.now();
      const maxPoints = parseInt(req.query.maxPoints, 10) || 500;
      const rows = await db.querySensorData(id, startTime, endTime, maxPoints);
      res.json({ data: rows.map(formatSensorRow) });
    } catch (err) {
      console.error('GET /history/batches/:id/data error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.patch('/batches/:id', validate('patchBatch'), async (req, res) => {
    try {
      const id = parseInt(req.params.id, 10);
      const exp = await db.findExperimentById(id);
      if (!exp) return res.status(404).json({ error: 'Batch not found' });
      if (req.body.status && req.body.status === 'stopped' && exp.status !== 'alarm_pending') {
        return res.status(400).json({ error: 'status can only be changed from alarm_pending to stopped' });
      }
      await db.updateBatch(id, req.body);
      res.json({ ok: true });
    } catch (err) {
      console.error('PATCH /history/batches/:id error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.delete('/batches/:id', async (req, res) => {
    try {
      const id = parseInt(req.params.id, 10);
      const exp = await db.findExperimentById(id);
      if (!exp) return res.status(404).json({ error: 'Batch not found' });
      if (['running', 'pending_start', 'alarm_pending'].includes(exp.status)) {
        return res.status(400).json({ error: '无法删除正在运行的实验，请先停止实验' });
      }
      await db.softDeleteBatch(id);
      res.json({ ok: true });
    } catch (err) {
      console.error('DELETE /history/batches/:id error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.post('/batches/:id/folder', async (req, res) => {
    try {
      await db.updateBatchFolder(parseInt(req.params.id, 10), req.body.folderId);
      res.json({ ok: true });
    } catch (err) {
      console.error('POST /history/batches/:id/folder error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/batches/:id/export', async (req, res) => {
    try {
      const id = parseInt(req.params.id, 10);
      const exp = await db.findExperimentById(id);
      if (!exp) return res.status(404).json({ error: 'Batch not found' });
      const rows = await db.querySensorData(id, 0, Date.now() * 2, 100000);
      res.setHeader('Content-Type', 'text/csv');
      res.setHeader('Content-Disposition', `attachment; filename=batch-${id}.csv`);
      res.write('ts,temperature,water_level,gas_concentration,pressure,heating_mode,target_temp,motor_a_gear,motor_b_gear,pump_on\n');
      for (const r of rows) {
        res.write(`${new Date(r.ts).getTime()},${r.temperature || ''},${r.water_level || ''},${r.gas_concentration || ''},${r.pressure || ''},${r.heating_mode || ''},${r.target_temp || ''},${r.motor_a_gear || ''},${r.motor_b_gear || ''},${r.pump_on != null ? r.pump_on : ''}\n`);
      }
      res.end();
    } catch (err) {
      console.error('GET /history/batches/:id/export error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/folders', async (req, res) => {
    try {
      const folders = await db.listFolders();
      res.json({ folders });
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.post('/folders', async (req, res) => {
    try {
      const id = await db.createFolder({ name: req.body.name, parentId: req.body.parentId });
      res.json({ id });
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.delete('/folders/:id', async (req, res) => {
    try {
      await db.deleteFolder(parseInt(req.params.id, 10));
      res.json({ ok: true });
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/alarms', async (req, res) => {
    try {
      const alarms = await db.queryAlarms({
        batchId: req.query.batchId ? parseInt(req.query.batchId, 10) : undefined,
        type: req.query.type ? parseInt(req.query.type, 10) : undefined,
        startTime: req.query.startTime ? parseInt(req.query.startTime, 10) : undefined,
        endTime: req.query.endTime ? parseInt(req.query.endTime, 10) : undefined,
        limit: parseInt(req.query.limit, 10) || 50,
        offset: parseInt(req.query.offset, 10) || 0,
      });
      res.json(alarms.map(formatAlarm));
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/operations', async (req, res) => {
    try {
      const ops = await db.queryOperations({
        batchId: req.query.batchId ? parseInt(req.query.batchId, 10) : undefined,
        action: req.query.action,
        result: req.query.result,
        startTime: req.query.startTime ? parseInt(req.query.startTime, 10) : undefined,
        endTime: req.query.endTime ? parseInt(req.query.endTime, 10) : undefined,
        limit: parseInt(req.query.limit, 10) || 50,
        offset: parseInt(req.query.offset, 10) || 0,
      });
      res.json(ops.map(formatOperation));
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  return router;
}

function formatBatch(row) {
  return {
    ...row,
    folderId: row.folder_id,
    started_at: row.started_at ? new Date(row.started_at).getTime() : null,
    stopped_at: row.stopped_at ? new Date(row.stopped_at).getTime() : null,
    created_at: row.created_at ? new Date(row.created_at).getTime() : null,
    updated_at: row.updated_at ? new Date(row.updated_at).getTime() : null,
  };
}

function formatSensorRow(row) {
  return { ...row, ts: new Date(row.ts).getTime() };
}

function formatAlarm(row) {
  return {
    ...row,
    ts: new Date(row.ts).getTime(),
    acknowledged_at: row.acknowledged_at ? new Date(row.acknowledged_at).getTime() : null,
  };
}

function formatOperation(row) {
  return {
    ...row,
    ts: new Date(row.ts).getTime(),
    value_json: row.value_json ? (typeof row.value_json === 'string' ? JSON.parse(row.value_json) : row.value_json) : null,
  };
}

module.exports = createHistoryRouter;
