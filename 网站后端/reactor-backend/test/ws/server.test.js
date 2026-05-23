const { describe, it, after } = require('node:test');
const assert = require('node:assert/strict');
const WebSocket = require('ws');
const WsManager = require('../../src/ws/server');

describe('WsManager', () => {
  let mgr;
  const PORT = 18081;

  after(() => { if (mgr) mgr.stop(); });

  it('accepts connections and broadcasts', async () => {
    mgr = new WsManager();
    mgr.start(PORT);

    const ws = new WebSocket(`ws://127.0.0.1:${PORT}/ws`);
    await new Promise((r) => ws.on('open', r));
    assert.equal(mgr.clientCount, 1);

    const received = new Promise((r) => ws.on('message', (d) => r(JSON.parse(d))));
    mgr.broadcast('temperature', { temperature: 83.2, ts: Date.now() });
    const msg = await received;
    assert.equal(msg.type, 'temperature');
    assert.equal(msg.data.temperature, 83.2);

    ws.close();
    await new Promise((r) => setTimeout(r, 50));
    assert.equal(mgr.clientCount, 0);
  });
});
