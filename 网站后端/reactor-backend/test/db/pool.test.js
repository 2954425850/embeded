const { describe, it } = require('node:test');
const assert = require('node:assert/strict');

describe('db pool', () => {
  it('can connect and execute query', async () => {
    const pool = require('../../src/db/pool');
    const [rows] = await pool.query('SELECT 1 AS n');
    assert.equal(rows[0].n, 1);
    await pool.end();
  });
});
