const pool = require('./pool');

// --- Experiments ---
async function insertExperiment({ name, targetTemp, heatingMode, motorAGear, motorBGear, waterAlarmLow, gasAlarmHigh, feedTarget }, conn) {
  const db = conn || pool;
  const [result] = await db.query(
    `INSERT INTO experiments (name, target_temp, heating_mode, motor_a_gear, motor_b_gear, water_alarm_low, gas_alarm_high, feed_target, status)
     VALUES (?, ?, ?, ?, ?, ?, ?, ?, 'pending_start')`,
    [name, targetTemp, heatingMode, motorAGear, motorBGear, waterAlarmLow, gasAlarmHigh, feedTarget]
  );
  return result.insertId;
}

async function updateExperimentStatus(id, status, extra = {}) {
  const sets = ['status = ?'];
  const params = [status];
  if (extra.startedAt !== undefined) { sets.push('started_at = ?'); params.push(extra.startedAt); }
  if (extra.stoppedAt !== undefined) { sets.push('stopped_at = ?'); params.push(extra.stoppedAt); }
  if (extra.durationSeconds !== undefined) { sets.push('duration_seconds = ?'); params.push(extra.durationSeconds); }
  if (extra.energyWh !== undefined) { sets.push('energy_wh = ?'); params.push(extra.energyWh); }
  params.push(id);
  await pool.execute(`UPDATE experiments SET ${sets.join(', ')} WHERE id = ?`, params);
}

async function findActiveExperiment() {
  const [rows] = await pool.execute(
    `SELECT * FROM experiments WHERE status IN ('running', 'alarm_pending', 'pending_start') AND deleted = FALSE LIMIT 1`
  );
  return rows[0] || null;
}

async function findExperimentById(id) {
  const [rows] = await pool.execute('SELECT * FROM experiments WHERE id = ?', [id]);
  return rows[0] || null;
}

async function lockActiveExperiments(conn) {
  const [rows] = await conn.execute(
    `SELECT id FROM experiments WHERE status IN ('running', 'alarm_pending', 'pending_start') AND deleted = FALSE FOR UPDATE`
  );
  return rows;
}

async function getExperimentCurrent() {
  const [rows] = await pool.execute(
    `SELECT * FROM experiments WHERE status IN ('running', 'alarm_pending', 'pending_start') AND deleted = FALSE LIMIT 1`
  );
  return rows[0] || null;
}

async function listBatches({ limit = 20, offset = 0 } = {}) {
  const [rows] = await pool.query(
    'SELECT * FROM experiments WHERE deleted = FALSE ORDER BY id DESC LIMIT ? OFFSET ?',
    [limit, offset]
  );
  return rows;
}

async function countBatches() {
  const [[{ cnt }]] = await pool.execute('SELECT COUNT(*) AS cnt FROM experiments WHERE deleted = FALSE');
  return cnt;
}

async function softDeleteBatch(id) {
  await pool.execute('UPDATE experiments SET deleted = TRUE WHERE id = ?', [id]);
}

async function updateBatch(id, fields) {
  const sets = [];
  const params = [];
  if (fields.name !== undefined) { sets.push('name = ?'); params.push(fields.name); }
  if (fields.notes !== undefined) { sets.push('notes = ?'); params.push(fields.notes); }
  if (fields.status !== undefined) { sets.push('status = ?'); params.push(fields.status); }
  if (sets.length === 0) return;
  params.push(id);
  await pool.execute(`UPDATE experiments SET ${sets.join(', ')} WHERE id = ?`, params);
}

async function updateBatchFolder(id, folderId) {
  await pool.execute('UPDATE experiments SET folder_id = ? WHERE id = ?', [folderId, id]);
}

// --- Sensor Data ---
async function insertSensorData(experimentId, row) {
  await pool.execute(
    `INSERT INTO sensor_data (experiment_id, ts, temperature, water_level, gas_concentration, pressure, heating_mode, target_temp, motor_a_gear, motor_b_gear, pump_on)
     VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`,
    [experimentId, row.ts, row.temperature, row.waterLevel, row.gasConcentration, row.pressure, row.heatingMode, row.targetTemp, row.motorAGear, row.motorBGear, row.pumpOn]
  );
}

async function querySensorData(experimentId, startTime, endTime, maxPoints = 500) {
  const [[{ cnt }]] = await pool.execute(
    'SELECT COUNT(*) AS cnt FROM sensor_data WHERE experiment_id = ? AND ts >= ? AND ts <= ?',
    [experimentId, new Date(startTime), new Date(endTime)]
  );
  const step = Math.max(1, Math.floor(cnt / maxPoints));
  if (step === 1) {
    const [rows] = await pool.execute(
      'SELECT * FROM sensor_data WHERE experiment_id = ? AND ts >= ? AND ts <= ? ORDER BY ts',
      [experimentId, new Date(startTime), new Date(endTime)]
    );
    return rows;
  }
  const [rows] = await pool.execute(
    `SELECT * FROM sensor_data WHERE experiment_id = ? AND ts >= ? AND ts <= ?
     AND MOD(id, ?) = 0 ORDER BY ts`,
    [experimentId, new Date(startTime), new Date(endTime), step]
  );
  return rows;
}

// --- Alarms ---
async function insertAlarm({ experimentId, alarmType, alarmValue, threshold, ts }) {
  await pool.execute(
    'INSERT INTO alarms (experiment_id, alarm_type, alarm_value, threshold, ts) VALUES (?, ?, ?, ?, ?)',
    [experimentId, alarmType, alarmValue, threshold, new Date(ts)]
  );
}

async function queryAlarms({ batchId, type, startTime, endTime, limit = 50, offset = 0 } = {}) {
  let sql = 'SELECT * FROM alarms WHERE 1=1';
  const params = [];
  if (batchId) { sql += ' AND experiment_id = ?'; params.push(batchId); }
  if (type) { sql += ' AND alarm_type = ?'; params.push(type); }
  if (startTime) { sql += ' AND ts >= ?'; params.push(new Date(startTime)); }
  if (endTime) { sql += ' AND ts <= ?'; params.push(new Date(endTime)); }
  sql += ' ORDER BY ts DESC LIMIT ? OFFSET ?';
  params.push(limit, offset);
  const [rows] = await pool.query(sql, params);
  return rows;
}

// --- Operation Logs ---
async function insertOperationLog({ experimentId, action, valueJson, result, errorMsg, retryCount, ts }) {
  await pool.execute(
    'INSERT INTO operation_logs (experiment_id, action, value_json, result, error_msg, retry_count, ts) VALUES (?, ?, ?, ?, ?, ?, ?)',
    [experimentId, action, valueJson ? JSON.stringify(valueJson) : null, result || 'ok', errorMsg || null, retryCount || 0, ts ? new Date(ts) : new Date()]
  );
}

async function queryOperations({ batchId, action, result, startTime, endTime, limit = 50, offset = 0 } = {}) {
  let sql = 'SELECT * FROM operation_logs WHERE 1=1';
  const params = [];
  if (batchId) { sql += ' AND experiment_id = ?'; params.push(batchId); }
  if (action) { sql += ' AND action = ?'; params.push(action); }
  if (result) { sql += ' AND result = ?'; params.push(result); }
  if (startTime) { sql += ' AND ts >= ?'; params.push(new Date(startTime)); }
  if (endTime) { sql += ' AND ts <= ?'; params.push(new Date(endTime)); }
  sql += ' ORDER BY ts DESC LIMIT ? OFFSET ?';
  params.push(limit, offset);
  const [rows] = await pool.query(sql, params);
  return rows;
}

// --- Folders ---
async function listFolders() {
  const [rows] = await pool.execute('SELECT * FROM folders ORDER BY id');
  return rows;
}

async function createFolder({ name, parentId }) {
  const [result] = await pool.execute('INSERT INTO folders (name, parent_id) VALUES (?, ?)', [name, parentId || null]);
  return result.insertId;
}

async function deleteFolder(id) {
  await pool.execute('DELETE FROM folders WHERE id = ?', [id]);
}

// --- Startup recovery ---
async function recoverPendingStarts() {
  const [result] = await pool.execute(
    "UPDATE experiments SET status = 'start_failed' WHERE status = 'pending_start'"
  );
  return result.affectedRows;
}

module.exports = {
  insertExperiment, updateExperimentStatus, findActiveExperiment, findExperimentById,
  lockActiveExperiments, getExperimentCurrent, listBatches, countBatches,
  softDeleteBatch, updateBatch, updateBatchFolder,
  insertSensorData, querySensorData,
  insertAlarm, queryAlarms,
  insertOperationLog, queryOperations,
  listFolders, createFolder, deleteFolder,
  recoverPendingStarts,
};
