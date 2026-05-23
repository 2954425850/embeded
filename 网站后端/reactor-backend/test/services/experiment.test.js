const { describe, it } = require('node:test');
const assert = require('node:assert/strict');

describe('ExperimentService', () => {
  it('module loads without error', () => {
    const ExperimentService = require('../../src/services/experiment');
    assert.ok(ExperimentService);
  });
});
