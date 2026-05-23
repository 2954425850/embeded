const { describe, it } = require('node:test');
const assert = require('node:assert/strict');

describe('history routes', () => {
  it('module loads', () => {
    const createRouter = require('../../src/routes/history');
    assert.ok(typeof createRouter === 'function');
  });
});
