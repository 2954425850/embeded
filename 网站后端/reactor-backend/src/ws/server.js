const { WebSocketServer } = require('ws');

class WsManager {
  constructor() {
    this.clients = new Set();
    this.wss = null;
  }

  start(port) {
    this.wss = new WebSocketServer({ port, path: '/ws' });
    this.wss.on('connection', (ws) => {
      this.clients.add(ws);
      ws.on('close', () => this.clients.delete(ws));
      ws.on('error', () => this.clients.delete(ws));
    });
    console.log(`WebSocket server listening on ws://0.0.0.0:${port}/ws`);
  }

  broadcast(type, data) {
    const msg = JSON.stringify({ type, data });
    for (const ws of this.clients) {
      if (ws.readyState === 1) {
        ws.send(msg);
      }
    }
  }

  get clientCount() {
    return this.clients.size;
  }

  stop() {
    if (this.wss) {
      for (const ws of this.clients) ws.terminate();
      this.wss.close();
    }
  }
}

module.exports = WsManager;
