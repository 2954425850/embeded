const VALID_MOTOR_GEARS = [0, 25, 50, 75, 100];

const schemas = {
  startExperiment: (body) => {
    const errors = [];
    if (!body.name || typeof body.name !== 'string' || body.name.trim().length === 0 || body.name.length > 100) {
      errors.push('name: string, 1-100 chars, not blank');
    }
    if (typeof body.targetTemp !== 'number' || body.targetTemp <= 0 || body.targetTemp > 200) {
      errors.push('targetTemp: number, 0 < x <= 200');
    }
    if (body.mode !== 0 && body.mode !== 1) {
      errors.push('mode: integer, 0 or 1');
    }
    if (!Number.isInteger(body.motorA) || !VALID_MOTOR_GEARS.includes(body.motorA)) {
      errors.push('motorA: integer, one of 0/25/50/75/100');
    }
    if (!Number.isInteger(body.motorB) || !VALID_MOTOR_GEARS.includes(body.motorB)) {
      errors.push('motorB: integer, one of 0/25/50/75/100');
    }
    if (typeof body.waterAlarmLow !== 'number' || body.waterAlarmLow < 0 || body.waterAlarmLow > 100) {
      errors.push('waterAlarmLow: number, 0 <= x <= 100');
    }
    if (typeof body.gasAlarmHigh !== 'number' || body.gasAlarmHigh <= 0) {
      errors.push('gasAlarmHigh: number, x > 0');
    }
    if (body.feedTarget !== undefined && (typeof body.feedTarget !== 'number' || body.feedTarget <= 0)) {
      errors.push('feedTarget: number, x > 0');
    }
    return errors;
  },

  targetTemp: (body) => {
    if (typeof body.value !== 'number' || body.value <= 0 || body.value > 200) return ['value: number, 0 < x <= 200'];
    return [];
  },

  motorGear: (body) => {
    if (!Number.isInteger(body.gear) || !VALID_MOTOR_GEARS.includes(body.gear)) return ['gear: integer, one of 0/25/50/75/100'];
    return [];
  },

  mode: (body) => {
    if (body.mode !== 0 && body.mode !== 1) return ['mode: integer, 0 or 1'];
    return [];
  },

  pump: (body) => {
    if (typeof body.on !== 'boolean') return ['on: boolean'];
    return [];
  },

  alarmThreshold: (body) => {
    const errors = [];
    if (typeof body.waterLow !== 'number' || body.waterLow < 0 || body.waterLow > 100) errors.push('waterLow: number, 0 <= x <= 100');
    if (typeof body.gasHigh !== 'number' || body.gasHigh <= 0) errors.push('gasHigh: number, x > 0');
    return errors;
  },

  patchBatch: (body) => {
    const errors = [];
    if (body.name !== undefined && (typeof body.name !== 'string' || body.name.trim().length === 0 || body.name.length > 100)) {
      errors.push('name: string, 1-100 chars');
    }
    if (body.status !== undefined && body.status !== 'stopped') {
      errors.push('status: only "stopped" allowed');
    }
    return errors;
  },

  dispenseStart: (body) => {
    if (typeof body.targetWeight !== 'number' || body.targetWeight <= 0 || body.targetWeight > 5000) return ['targetWeight: number, 0 < x <= 5000'];
    return [];
  },
};

function validate(schemaName) {
  return (req, res, next) => {
    const checker = schemas[schemaName];
    if (!checker) return next();
    const errors = checker(req.body || {});
    if (errors.length > 0) {
      return res.status(400).json({ error: 'Validation failed', details: errors });
    }
    next();
  };
}

module.exports = { validate, schemas, VALID_MOTOR_GEARS };
