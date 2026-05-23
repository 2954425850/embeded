const { describe, it } = require('node:test');
const assert = require('node:assert/strict');

describe('command routes', () => {
  it('module loads', () => {
    const createRouter = require('../../src/routes/command');
    assert.ok(typeof createRouter === 'function');
  });
});
