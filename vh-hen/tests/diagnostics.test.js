const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");

const html = fs.readFileSync("vh-hen/diagnostics.html", "utf8");
const script = html.match(/<script>([\s\S]*?)<\/script>/i)?.[1];
assert.ok(script, "inline diagnostics script must exist");

function boot(userAgent = "Mozilla/5.0 (PlayStation 4 14.02) AppleWebKit/605.1.15") {
  const elements = new Map();
  const storage = new Map();
  const handlers = new Map();
  function element(id = "") {
    return {
      id, textContent: "", className: "", value: "", innerHTML: "",
      children: [], appendChild(child) { this.children.push(child); },
      addEventListener(name, callback) { handlers.set(id + ":" + name, callback); }
    };
  }
  const ids = ["detected","firmware","check","reset","result","checks","report","copy"];
  ids.forEach(id => elements.set(id, element(id)));
  const document = {
    getElementById(id) { return elements.get(id); },
    createElement() { return element(); }
  };
  const navigator = {
    userAgent, onLine: true,
    clipboard: { writeText: async () => {} }
  };
  const window = {
    fetch() {}, Promise, TextEncoder, WebAssembly
  };
  const context = {
    document, navigator, window, localStorage: {
      setItem(k,v) { storage.set(k,v); },
      getItem(k) { return storage.get(k) ?? null; },
      removeItem(k) { storage.delete(k); }
    },
    Date, RegExp, String, Array, Object, Promise
  };
  vm.runInNewContext(script, context);
  return { elements, handlers, storage };
}

test("treats a PS4 14.02 user-agent only as an untrusted hint", () => {
  const { elements, handlers } = boot();
  assert.equal(elements.get("detected").textContent, "14.02 · ненадёжный признак");
  assert.match(elements.get("result").textContent, /не подтверждена/i);
  assert.ok(elements.get("report").textContent.includes("Firmware UA hint: 14.02 (untrusted)"));
  assert.match(elements.get("report").textContent, /Research target string match: no/);
  elements.get("firmware").value = "14.02";
  handlers.get("check:click")();
  assert.match(elements.get("result").textContent, /совпадает с целью/);
});

test("does not infer firmware when the user-agent has no version", () => {
  const { elements } = boot("Mozilla/5.0 (PlayStation 4)");
  assert.equal(elements.get("detected").textContent, "Не определена");
  assert.match(elements.get("report").textContent, /Research target string match: no/);
});

test("manual check accepts only the exact 14.02 string", () => {
  for (const value of ["14.020", "14.2", "13.02", "14.02.1"]) {
    const { elements, handlers } = boot("unknown");
    elements.get("firmware").value = value;
    handlers.get("check:click")();
    assert.match(elements.get("result").textContent, /не подтверждена/i, value);
  }
  const { elements, handlers } = boot("unknown");
  elements.get("firmware").value = "14.02";
  handlers.get("check:click")();
  assert.match(elements.get("result").textContent, /совпадает с целью/);
});

test("diagnostics leaves no persistent local-storage test key", () => {
  const { storage } = boot();
  assert.equal(storage.size, 0);
});

test("page contains no remote scripts, frames, or exploit execution primitives", () => {
  assert.doesNotMatch(html, /<script\s+[^>]*src=/i);
  assert.doesNotMatch(html, /<(iframe|object|embed)\b/i);
  assert.doesNotMatch(script, /\b(eval|Function)\s*\(/);
});
