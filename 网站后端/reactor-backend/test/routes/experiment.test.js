const { describe, it } = require('node:test');
const assert = require('node:assert/strict');

describe('experiment routes', () => {
  it('module loads', () => {
    const createRouter = require('../../src/routes/experiment');
    assert.ok(typeof createRouter === 'function');
  });
});
