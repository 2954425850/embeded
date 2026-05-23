module.exports = {
  apps: [{
    name: 'reactor-backend',
    script: 'src/index.js',
    instances: 1,
    max_memory_restart: '500M',
    env: {
      NODE_ENV: 'production',
    },
    log_date_format: 'YYYY-MM-DD HH:mm:ss',
    error_file: '~/.pm2/logs/reactor-backend-error.log',
    out_file: '~/.pm2/logs/reactor-backend-out.log',
  }],
};
