/* Breakpoint conditions, hit counts, logpoints and watch expressions over one VM
 * snapshot: a port of tools/bgdi-dap/expression.h. Scopes map a scope name
 * ("private", "public", "local", "global") to [{ name, value }], with values as
 * bgdi-debug prints them (numbers, or strings in double quotes). */

export const upper = (s) => String(s).toUpperCase();

export function display(v) {
  if (typeof v === 'number') {
    if (!Number.isFinite(v)) throw new Error('Non-finite result');
    if (Number.isInteger(v) && Math.abs(v) < 9e15) return String(v);
    return String(v);
  }
  return JSON.stringify(v);
}

export function truth(v) {
  if (typeof v === 'string') return v.length > 0;
  return typeof v === 'boolean' ? v : v !== 0;
}

// The variable named key, as NAME or SCOPE.NAME; { scope, variable } or null.
export function lookup(scopes, key) {
  const name = upper(key);
  for (const label of ['private', 'public', 'local', 'global']) {
    const list = scopes[label];
    if (!list) continue;
    const prefix = upper(label) + '.';
    for (const v of list) {
      const variable = upper(v.name);
      if (name === variable || name === prefix + variable) return { scope: label, variable: v };
    }
  }
  return null;
}

const OPS = [
  ['||', 1], ['&&', 2], ['==', 3], ['!=', 3], ['<>', 3], ['<=', 4], ['>=', 4],
  ['<', 4], ['>', 4], ['+', 5], ['-', 5], ['*', 6], ['/', 6], ['%', 6]
];

function number(v) {
  if (typeof v === 'boolean') return v ? 1 : 0;
  if (typeof v !== 'number') throw new Error('Expected a number');
  return v;
}

function apply(op, a, b) {
  if (op === '&&') return truth(a) && truth(b);
  if (op === '||') return truth(a) || truth(b);
  if (op === '==' || op === '!=' || op === '<>') {
    const equal = typeof a === 'string' || typeof b === 'string' ? a === b : number(a) === number(b);
    return op === '==' ? equal : !equal;
  }
  if (op === '+' && typeof a === 'string' && typeof b === 'string') return a + b;
  const x = number(a);
  const y = number(b);
  switch (op) {
    case '<': return x < y;
    case '<=': return x <= y;
    case '>': return x > y;
    case '>=': return x >= y;
    case '+': return x + y;
    case '-': return x - y;
    case '*': return x * y;
  }
  if (y === 0) throw new Error('Division by zero');
  return op === '/' ? x / y : x % y;
}

// Read-only, bounded evaluator. Without scopes it only checks the syntax.
export class Expression {
  constructor(text, scopes) {
    this.text = String(text);
    this.scopes = scopes || null;
    this.pos = 0;
  }

  skip() {
    while (this.pos < this.text.length && /\s/.test(this.text[this.pos])) this.pos++;
  }

  take(token) {
    this.skip();
    if (!this.text.startsWith(token, this.pos)) return false;
    this.pos += token.length;
    return true;
  }

  expect(token) {
    if (!this.take(token)) throw new Error('Expected ' + token);
  }

  identifier() {
    this.skip();
    const start = this.pos;
    while (this.pos < this.text.length && /[A-Za-z0-9_]/.test(this.text[this.pos])) this.pos++;
    if (this.pos === start) throw new Error('Expected a variable or value');
    return this.text.slice(start, this.pos);
  }

  atom(live, depth) {
    if (this.take('(')) {
      const v = this.parse(1, live, depth + 1);
      this.expect(')');
      return v;
    }
    for (const op of ['!', '-', '+']) {
      if (this.take(op)) {
        const v = this.parse(7, live, depth + 1);
        if (!live) return 0;
        if (op === '!') return !truth(v);
        return op === '-' ? -number(v) : number(v);
      }
    }
    if (this.pos >= this.text.length) throw new Error('Incomplete expression');
    const c = this.text[this.pos];
    if (c === '"' || c === "'") {
      this.pos++;
      let value = '';
      while (this.pos < this.text.length && this.text[this.pos] !== c) {
        if (this.text[this.pos] === '\\' && ++this.pos === this.text.length) throw new Error('Missing escaped character');
        value += this.text[this.pos++];
      }
      if (this.pos === this.text.length) throw new Error('Unterminated string');
      this.pos++;
      return value;
    }
    if (/[0-9.]/.test(c)) {
      const m = /^(?:\d+\.?\d*(?:[eE][+-]?\d+)?|\.\d+(?:[eE][+-]?\d+)?)/.exec(this.text.slice(this.pos));
      const n = m ? Number(m[0]) : NaN;
      if (!m || !Number.isFinite(n)) throw new Error('Invalid number');
      this.pos += m[0].length;
      return n;
    }
    let name = this.identifier();
    if (upper(name) === 'TRUE') return true;
    if (upper(name) === 'FALSE') return false;
    for (;;) {
      if (this.take('.')) name += '.' + this.identifier();
      else if (this.take('[')) {
        const index = this.parse(1, live, depth + 1);
        this.expect(']');
        if (live) name += '[' + display(index) + ']';
      } else break;
    }
    if (!live) return 0;
    const found = lookup(this.scopes, name);
    if (!found) throw new Error('Unknown variable: ' + name);
    const raw = String(found.variable.value);
    if (raw.length >= 2 && raw[0] === '"' && raw[raw.length - 1] === '"') return raw.slice(1, -1);
    const n = raw.trim() === raw && raw !== '' ? Number(raw) : NaN;
    if (!Number.isFinite(n)) throw new Error('Invalid numeric value: ' + name);
    return n;
  }

  parse(min, live, depth) {
    if (depth > 64) throw new Error('Expression nesting limit exceeded');
    let left = this.atom(live, depth);
    for (;;) {
      this.skip();
      let matched = false;
      for (const [op, prec] of OPS) {
        if (!this.text.startsWith(op, this.pos)) continue;
        if (prec < min) return left;
        this.pos += op.length;
        const rightLive = live && !(op === '&&' && !truth(left)) && !(op === '||' && truth(left));
        const right = this.parse(prec + 1, rightLive, depth + 1);
        if (live) left = apply(op, left, right);
        matched = true;
        break;
      }
      if (!matched) return left;
    }
  }

  run() {
    if (this.text.length > 4096) throw new Error('Expression too long');
    const result = this.parse(1, this.scopes !== null, 0);
    if (this.pos !== this.text.length) throw new Error('Unexpected token at column ' + (this.pos + 1));
    return result;
  }
}

// A logpoint message: {expression} is replaced by its value; {{ and }} are braces.
export function interpolate(message, scopes) {
  let out = '';
  for (let i = 0; i < message.length;) {
    const c = message[i++];
    if (c !== '{' && c !== '}') {
      out += c;
      continue;
    }
    if (i < message.length && message[i] === c) {
      out += c;
      i++;
      continue;
    }
    const end = message.indexOf('}', i);
    if (c === '}' || end < 0) throw new Error('Unmatched logpoint brace');
    const value = new Expression(message.slice(i, end), scopes).run();
    out += typeof value === 'string' ? value : display(value);
    i = end + 1;
  }
  return out;
}

// A source or data breakpoint as DAP sends it: condition, hitCondition, logMessage.
export class Rule {
  constructor(id, b) {
    this.id = id;
    this.condition = b.condition || '';
    this.log = b.logMessage || '';
    this.hit = (b.hitCondition || '').replace(/\s/g, '');
    this.logpoint = 'logMessage' in b && b.logMessage != null;
    this.count = 0;
    if (this.condition) new Expression(this.condition, null).run();
    if (this.logpoint) interpolate(this.log, null);
    if (this.hit && !/^(>=|==|%)?[0-9]{1,17}$/.test(this.hit)) throw new Error('Use N, ==N, >=N or %N for hit counts');
    if (this.hit && !Number(this.hit.replace(/^\D+/, ''))) throw new Error('Use N, ==N, >=N or %N for hit counts');
  }

  matches(scopes, backwards = false) {
    if (!backwards) this.count++;
    if (this.hit) {
      const n = Number(this.hit.replace(/^\D+/, ''));
      const op = this.hit[0];
      if (op === '%' ? this.count % n !== 0 : op === '>' ? this.count < n : this.count !== n) return false;
    }
    return !this.condition || truth(new Expression(this.condition, scopes).run());
  }
}
