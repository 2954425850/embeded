const HEATER_POWER_W = 500;
const MIN_DUTY = 0.2;
const MAX_DUTY = 1.0;

function calcDuty(targetTemp, currentTemp) {
  if (!targetTemp || targetTemp <= 0) return MIN_DUTY;
  const diff = Math.abs(targetTemp - currentTemp);
  return Math.max(MIN_DUTY, Math.min(MAX_DUTY, diff / targetTemp));
}

function calcEnergyIncrement(targetTemp, currentTemp, intervalSeconds) {
  const duty = calcDuty(targetTemp, currentTemp);
  return (duty * HEATER_POWER_W * intervalSeconds) / 3600;
}

module.exports = { calcDuty, calcEnergyIncrement, HEATER_POWER_W, MIN_DUTY };
