require('dotenv').config();

module.exports = {
  mqtt: {
    broker: process.env.MQTT_BROKER || 'mqtt://8.130.74.129:1883',
    username: process.env.MQTT_USERNAME || 'backend',
    password: process.env.MQTT_PASSWORD || '',
  },
  mysql: {
    host: process.env.MYSQL_HOST || '127.0.0.1',
    port: parseInt(process.env.MYSQL_PORT, 10) || 3306,
    user: process.env.MYSQL_USER || 'root',
    password: process.env.MYSQL_PASSWORD || '',
    database: process.env.MYSQL_DATABASE || 'reactor',
    waitForConnections: true,
    connectionLimit: 10,
    queueLimit: 0,
  },
  restPort: parseInt(process.env.REST_PORT, 10) || 3000,
  wsPort: parseInt(process.env.WS_PORT, 10) || 8080,
};
