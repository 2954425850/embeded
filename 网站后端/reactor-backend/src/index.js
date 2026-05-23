const path = require('path');
const express = require('express');
const cors = require('cors');
const config = require('./config');
const pool = require('./db/pool');

// WebSocket
const WsManager = require('./ws/server');
const wsManager = new WsManager();

// MQTT
const mqttClient = require('./mqtt/client');
const { createHandlers, setLatestPump } = require('./mqtt/handlers');
const commander = require('./mqtt/commander');

// Services
const DataWriter = require('./services/dataWriter');
const ExperimentService = require('./services/experiment');

const dataWriter = new DataWriter();
const experimentService = new ExperimentService(wsManager, dataWriter);

// Routes
const createExperimentRouter = require('./routes/experiment');
const createHistoryRouter = require('./routes/history');
const createCommandRouter = require('./routes/command');

async function main() {
  // 1. Start WebSocket
  wsManager.start(config.wsPort);

  // 2. Connect MQTT
  const mqtt = mqttClient.connect();
  commander.setMqttClient(mqtt);

  mqtt.on('connect', () => {
    console.log('MQTT connected, subscribing to reactor/*');
    mqtt.subscribe('reactor/#', { qos: 1 });
  });

  // 3. Setup MQTT handlers
  const handlers = createHandlers(wsManager, dataWriter, experimentService);
  mqtt.on('message', (topic, message) => {
    const handler = handlers[topic];
    if (handler) {
      try {
        handler(topic, message.toString());
      } catch (err) {
        console.error(`Handler error for ${topic}:`, err);
      }
    }
  });

  // 4. Setup Express
  const app = express();
  app.use(cors());
  app.use(express.json());

  app.use('/api/experiment', createExperimentRouter(experimentService));
  app.use('/api/history', createHistoryRouter());
  app.use('/api/command', createCommandRouter());

  // Health check
  app.get('/api/health', (req, res) => {
    res.json({ status: 'ok', wsClients: wsManager.clientCount });
  });

  // Patch experiment status (for alarm_pending -> stopped manual override)
  const { validate } = require('./middleware/validate');
  const db = require('./db/queries');
  app.patch('/api/experiment/:id', validate('patchBatch'), async (req, res) => {
    try {
      const id = parseInt(req.params.id, 10);
      const exp = await db.findExperimentById(id);
      if (!exp) return res.status(404).json({ error: 'Experiment not found' });
      if (req.body.status === 'stopped' && exp.status !== 'alarm_pending') {
        return res.status(400).json({ error: 'Can only change alarm_pending to stopped' });
      }
      await db.updateBatch(id, req.body);
      res.json({ ok: true });
    } catch (err) {
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  // 5. Recover pending_start experiments from previous crash
  await experimentService.recoverPendingStarts();

  // 6. Serve frontend static files
  const publicDir = path.join(__dirname, '..', 'public');
  app.use(express.static(publicDir));
  app.get('*', (req, res) => {
    if (req.path.startsWith('/api/')) return;  // let API routes handle 404 themselves
    res.sendFile(path.join(publicDir, 'index.html'));
  });

  // 7. Start Express
  app.listen(config.restPort, () => {
    console.log(`REST API listening on port ${config.restPort}`);
    console.log(`WebSocket listening on port ${config.wsPort}`);
  });
}

main().catch((err) => {
  console.error('Fatal error:', err);
  process.exit(1);
});

// Graceful shutdown
process.on('SIGTERM', async () => {
  console.log('Shutting down...');
  wsManager.stop();
  mqtt.end();
  await pool.end();
  process.exit(0);
});
