// A small Extism host that keeps the calls of a plug-in for the reader.
//
// It has only the part of the Extism kernel that the examples use. For your own program, use an
// Extism host SDK.

const encode = (text) => new TextEncoder().encode(text);
const decode = (bytes) => new TextDecoder().decode(bytes);
// Text in quotes. JSON has its own, so it stays as it is.
const quote = (bytes) => {
  const text = decode(bytes);
  return text.startsWith("{") ? text : `"${text}"`;
};

export class Host {
  constructor() {
    this.vars = new Map();
  }

  // Calls `name` with the input. `config` is an object, and `user` has the functions of
  // extism:host/user. Returns the exit code, the output or the error, and the calls.
  call(module, name, input, config, user) {
    this.input = encode(input);
    this.view = new DataView(this.input.buffer);
    this.blocks = new Map();
    this.next = 8;
    this.output = new Uint8Array();
    this.error = "";
    this.calls = [];
    const instance = new WebAssembly.Instance(module, this.imports(config, user));
    instance.exports.__wasm_call_ctors?.();
    const code = instance.exports[name]();
    return { code, output: decode(this.output), error: this.error, calls: this.calls };
  }

  // Keeps one call for the reader. The same call many times is one line.
  note(asks, answers, isValue) {
    const last = this.calls.at(-1);
    if (last?.asks === asks) last.times += 1;
    else this.calls.push({ asks, answers, isValue, times: 1 });
  }

  store(bytes) {
    if (bytes.length === 0) return 0n;
    const offset = this.next;
    this.next += (bytes.length + 15) & ~7;
    this.blocks.set(offset, bytes.slice());
    return BigInt(offset);
  }

  block(offset) {
    return this.blocks.get(Number(offset)) ?? new Uint8Array();
  }

  // The block that has the address, and where the address is in it.
  find(address) {
    for (const [offset, bytes] of this.blocks) {
      if (address >= offset && address < offset + bytes.length) return [bytes, address - offset];
    }
    throw new RangeError(`no block at ${address}`);
  }

  imports(config, user) {
    const copy = () => this.note("copies the input", "eight bytes at a time", false);
    const word = (bytes, at) => new DataView(bytes.buffer, bytes.byteOffset).getBigUint64(at, true);
    const log = (level) => (offset) =>
      this.note(`log_${level}(${quote(this.block(offset))})`, "writes it to the log", false);
    const lookup = (kind, get) => (offset) => {
      const key = decode(this.block(offset));
      const value = get(key);
      const bytes = value === undefined ? new Uint8Array() : typeof value === "string" ? encode(value) : value;
      this.note(`${kind}("${key}")`, bytes.length ? quote(bytes) : "no value", true);
      return this.store(bytes);
    };
    return {
      "extism:host/env": {
        input_length: () => {
          this.note("input_length()", `${this.input.length} bytes`, true);
          return BigInt(this.input.length);
        },
        input_load_u8: (at) => (copy(), this.input[Number(at)]),
        input_load_u64: (at) => (copy(), this.view.getBigUint64(Number(at), true)),
        alloc: (length) => this.store(new Uint8Array(Number(length))),
        free: (offset) => void this.blocks.delete(Number(offset)),
        length: (offset) => BigInt(this.block(offset).length),
        load_u8: (address) => {
          const [bytes, at] = this.find(Number(address));
          return bytes[at];
        },
        load_u64: (address) => word(...this.find(Number(address))),
        store_u8: (address, byte) => {
          const [bytes, at] = this.find(Number(address));
          bytes[at] = byte;
        },
        store_u64: (address, value) => {
          const [bytes, at] = this.find(Number(address));
          new DataView(bytes.buffer).setBigUint64(at, value, true);
        },
        output_set: (offset, length) => {
          this.output = this.block(offset).slice(0, Number(length));
          this.note(`output_set(${quote(this.output)})`, "keeps it as the output", false);
        },
        error_set: (offset) => {
          this.error = decode(this.block(offset));
          this.note(`error_set("${this.error}")`, "keeps it as the error", false);
        },
        config_get: lookup("config_get", (key) => config[key]),
        var_get: lookup("var_get", (key) => this.vars.get(key)),
        var_set: (key, value) => {
          const name = decode(this.block(key));
          const bytes = this.block(value);
          if (bytes.length) this.vars.set(name, bytes.slice());
          else this.vars.delete(name);
          this.note(`var_set("${name}", ${quote(bytes)})`, "keeps it for the next call", false);
        },
        get_log_level: () => {
          this.note("get_log_level()", "info", true);
          return 2;
        },
        log_trace: log("trace"),
        log_debug: log("debug"),
        log_info: log("info"),
        log_warn: log("warn"),
        log_error: log("error"),
      },
      "extism:host/user": Object.fromEntries(
        Object.entries(user).map(([name, run]) => [
          name,
          (offset) => {
            const text = decode(this.block(offset));
            const reply = run(text);
            this.note(`${name}("${text}")`, `"${reply}"`, true);
            return this.store(encode(reply));
          },
        ]),
      ),
    };
  }
}
