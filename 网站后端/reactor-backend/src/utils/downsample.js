class DownsampleBuffer {
  constructor() {
    this.values = [];
  }

  add(value) {
    this.values.push(value);
  }

  flush() {
    if (this.values.length === 0) return null;
    const avg = this.values.reduce((s, v) => s + v, 0) / this.values.length;
    this.values = [];
    return avg;
  }

  peek() {
    if (this.values.length === 0) return null;
    return this.values[this.values.length - 1];
  }

  get length() {
    return this.values.length;
  }
}

module.exports = DownsampleBuffer;
