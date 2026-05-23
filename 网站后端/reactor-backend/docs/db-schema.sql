CREATE DATABASE IF NOT EXISTS reactor DEFAULT CHARACTER SET utf8mb4;
USE reactor;

CREATE TABLE IF NOT EXISTS folders (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL COMMENT '文件夹名称',
  parent_id INT DEFAULT NULL COMMENT '父文件夹ID',
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  FOREIGN KEY (parent_id) REFERENCES folders(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS experiments (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL COMMENT '批次名称',
  folder_id INT DEFAULT NULL COMMENT '所属文件夹',
  status ENUM('pending_start', 'running', 'stopped', 'alarm_stopped', 'alarm_pending', 'start_failed') DEFAULT 'stopped',
  deleted BOOLEAN DEFAULT FALSE,
  target_temp FLOAT DEFAULT NULL,
  heating_mode TINYINT DEFAULT NULL,
  motor_a_gear TINYINT DEFAULT 0,
  motor_b_gear TINYINT DEFAULT 0,
  water_alarm_low FLOAT DEFAULT NULL,
  gas_alarm_high FLOAT DEFAULT NULL,
  feed_target FLOAT DEFAULT NULL,
  started_at DATETIME(3) DEFAULT NULL,
  stopped_at DATETIME(3) DEFAULT NULL,
  duration_seconds INT DEFAULT 0,
  energy_wh FLOAT DEFAULT 0,
  notes TEXT DEFAULT NULL,
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
  updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  FOREIGN KEY (folder_id) REFERENCES folders(id) ON DELETE SET NULL,
  INDEX idx_status_deleted (status, deleted)
);

CREATE TABLE IF NOT EXISTS sensor_data (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT NOT NULL,
  ts DATETIME(3) NOT NULL,
  temperature FLOAT DEFAULT NULL,
  water_level FLOAT DEFAULT NULL,
  gas_concentration FLOAT DEFAULT NULL,
  pressure FLOAT DEFAULT NULL,
  heating_mode TINYINT DEFAULT NULL,
  target_temp FLOAT DEFAULT NULL,
  motor_a_gear TINYINT DEFAULT NULL,
  motor_b_gear TINYINT DEFAULT NULL,
  pump_on BOOLEAN DEFAULT NULL,
  INDEX idx_experiment_ts (experiment_id, ts),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS alarms (
  id INT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT NOT NULL,
  alarm_type TINYINT NOT NULL,
  alarm_value FLOAT NOT NULL,
  threshold FLOAT NOT NULL,
  ts DATETIME(3) NOT NULL,
  acknowledged BOOLEAN DEFAULT FALSE,
  acknowledged_at DATETIME DEFAULT NULL,
  INDEX idx_experiment_ts (experiment_id, ts),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS operation_logs (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT DEFAULT NULL,
  action VARCHAR(50) NOT NULL,
  value_json JSON DEFAULT NULL,
  result VARCHAR(20) DEFAULT 'ok',
  error_msg VARCHAR(200) DEFAULT NULL,
  retry_count TINYINT DEFAULT 0,
  ts DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  INDEX idx_experiment_ts (experiment_id, ts),
  INDEX idx_result (result),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE SET NULL
);
