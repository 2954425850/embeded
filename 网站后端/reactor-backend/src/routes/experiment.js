const { Router } = require('express');
const { validate } = require('../middleware/validate');

function createExperimentRouter(experimentService) {
  const router = Router();

  router.post('/start', validate('startExperiment'), async (req, res) => {
    try {
      const result = await experimentService.start(req.body);
      if (result.error) return res.status(result.error).json({ error: result.message });
      res.json(result);
    } catch (err) {
      console.error('POST /experiment/start error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.post('/stop', async (req, res) => {
    try {
      const result = await experimentService.stop();
      if (result.error) return res.status(result.error).json({ error: result.message });
      res.json(result);
    } catch (err) {
      console.error('POST /experiment/stop error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  router.get('/current', async (req, res) => {
    try {
      const exp = await experimentService.getCurrent();
      if (!exp) return res.json({ status: 'idle' });
      res.json(exp);
    } catch (err) {
      console.error('GET /experiment/current error:', err);
      res.status(500).json({ error: 'Internal server error' });
    }
  });

  return router;
}

module.exports = createExperimentRouter;
