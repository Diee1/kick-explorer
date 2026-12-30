/* Drives an Edge or Chrome page through the debugging protocol, with simulated mouse and keyboard. Used by ui_test.js (the page in
   a browser without a window) and vst3_test.js (the page inside the plugin). */
"use strict";
const fs = require("fs"), path = require("path"), sleep = ms => new Promise(r => setTimeout(r, ms));
/* waits for something to come true, for up to 8 s, and returns it: a busy computer takes longer than a fixed wait allows for */
async function until(f){ let r; for(const end = Date.now() + 8000;;){ try{ r = await f(); }catch(e){ r = false; } if(r || Date.now() > end) return r; await sleep(40); } }

/* the address of the page open on that port (waits for it to show up, for up to `wait` ms) */
async function find(port, wait = 30000){
  let last = "nothing";
  for(const end = Date.now() + wait; Date.now() < end;){ try{ const l = await (await fetch(`http://127.0.0.1:${port}/json`)).json(), t = l.find(t => t.type === "page" && t.webSocketDebuggerUrl); if(t) return t.webSocketDebuggerUrl; last = "these targets: " + JSON.stringify(l.map(t => [t.type, t.url])); }catch(e){ last = String(e.cause && e.cause.code || e); } await sleep(50); }
  throw new Error(`there is no page on port ${port} after ${wait / 1000} s. Last answer: ${last}`);
}
async function connect(url, name, shots){
  const ws = new WebSocket(url); await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; });
  let id = 0; const wait = new Map(), errors = [];
  ws.onmessage = m => { const o = JSON.parse(m.data); if(o.id){ const p = wait.get(o.id); if(!p) return; wait.delete(o.id); o.error ? p[1](new Error(o.error.message)) : p[0](o.result); }
    else if(o.method === "Runtime.exceptionThrown") errors.push(o.params.exceptionDetails.exception?.description || o.params.exceptionDetails.text); };
  /* an answer that never comes is a failure, not a test that hangs forever */
  const send = (method, params) => new Promise((ok, no) => { const k = ++id, t = setTimeout(() => { wait.delete(k); no(new Error(name + ": no answer to " + method)); }, 60000);
    wait.set(k, [r => { clearTimeout(t); ok(r); }, e => { clearTimeout(t); no(e); }]); ws.send(JSON.stringify({ id:k, method, params:params || {} })); });
  await send("Runtime.enable"); await send("Page.enable");
  const T = { name, errors, send, end:() => ws.close(),
    loaded: async () => { for(let i = 0; i < 200; i++){ const r = await send("Runtime.evaluate", { expression:'document.readyState === "complete" && typeof WAVE === "object" && !!WAVE', returnByValue:true }); if(r.result.value) return; await sleep(50); } throw new Error(name + ": the page didn't load"); },
    reload: async () => { await T.js("window.OLD_PAGE = true"); await send("Page.reload"); await until(() => T.js("return !window.OLD_PAGE")); await T.loaded(); },
    js: async code => { const r = await send("Runtime.evaluate", { expression:`(function(){ ${code} })()`, returnByValue:true, awaitPromise:true }); if(r.exceptionDetails) throw new Error(name + ": " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; },
    mouse: (type, x, y, o) => send("Input.dispatchMouseEvent", Object.assign({ type, x, y, button:type === "mouseMoved" && !(o && o.held) ? "none" : "left", buttons:o && o.held ? 1 : 0, clickCount:1 }, o && o.extra)),
    rect: sel => T.js(`var e = document.querySelector(${JSON.stringify(sel)}); if(!e) return null; var r = e.getBoundingClientRect(); return { x:r.left + r.width / 2, y:r.top + r.height / 2, l:r.left, w:r.width, t:r.top, h:r.height };`),
    click: async (sel, extra) => { const r = await T.rect(sel); if(!r) throw new Error(name + ": can't find " + sel); await T.mouse("mouseMoved", r.x, r.y); await T.mouse("mousePressed", r.x, r.y, { extra }); await T.mouse("mouseReleased", r.x, r.y, { extra }); },
    drag: async (sel, dx, mod) => { const r = await T.rect(sel), x = r.l + r.w * .3, y = r.y, extra = { modifiers:mod || 0 }; await T.mouse("mouseMoved", x, y); await T.mouse("mousePressed", x, y, { extra });
      for(let i = 1; i <= 10; i++) await T.mouse("mouseMoved", x + dx * i / 10, y, { held:1, extra }); await T.mouse("mouseReleased", x + dx, y, { extra }); return r.w; },
    key: async (key, code, mod, txt) => { const o = { key, code:code || key, windowsVirtualKeyCode:{ Enter:13, Escape:27, z:90, y:89, " ":32 }[key] || 0, modifiers:mod || 0 }; await send("Input.dispatchKeyEvent", Object.assign({ type:txt ? "keyDown" : "rawKeyDown", text:txt }, o)); await send("Input.dispatchKeyEvent", Object.assign({ type:"keyUp" }, o)); },
    type: t => send("Input.insertText", { text:t }),
    shot: async file => { if(!shots) return; await sleep(120); const r = await send("Page.captureScreenshot", { format:"png" }); fs.mkdirSync(shots, { recursive:true }); fs.writeFileSync(path.join(shots, file + ".png"), Buffer.from(r.data, "base64")); }
  };
  return T;
}
/* counts what is checked and prints only what fails */
const score = { count:0, fails:0 };
function check(ok, what, extra){ score.count++; if(!ok){ score.fails++; console.log("  FAIL  " + what + (extra != null ? "  → " + (typeof extra === "string" ? extra : JSON.stringify(extra)) : "")); } return ok; }
module.exports = { sleep, until, find, connect, check, score };
