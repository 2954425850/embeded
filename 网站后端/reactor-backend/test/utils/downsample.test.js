const { describe, it } = require('node:test');
const assert = require('node:assert/strict');
const DownsampleBuffer = require('../../src/utils/downsample');

describe('DownsampleBuffer', () => {
  it('returns null on empty flush', () => {
    const buf = new DownsampleBuffer();
    assert.equal(buf.flush(), null);
  });

  it('computes average on flush', () => {
    const buf = new DownsampleBuffer();
    buf.add(10);
    buf.add(20);
    buf.add(30);
    assert.equal(buf.flush(), 20);
  });

  it('clears after flush', () => {
    const buf = new DownsampleBuffer();
    buf.add(5);
    buf.flush();
    assert.equal(buf.flush(), null);
  });

  it('peek returns last value without clearing', () => {
    const buf = new DownsampleBuffer();
    buf.add(1);
    buf.add(2);
    assert.equal(buf.peek(), 2);
    assert.equal(buf.length, 2);
  });
});
