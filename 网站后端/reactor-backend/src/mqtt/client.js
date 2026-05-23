const mqtt = require('mqtt');
const config = require('../config');

let client = null;

function connect() {
  client = mqtt.connect(config.mqtt.broker, {
    username: config.mqtt.username,
    password: config.mqtt.password,
    reconnectPeriod: 5000,
    qos: 1,
  });
  client.on('connect', () => console.log('MQTT connected'));
  client.on('error', (err) => console.error('MQTT error:', err.message));
  client.on('offline', () => console.warn('MQTT offline'));
  return client;
}

function getClient() {
  return client;
}

module.exports = { connect, getClient };
