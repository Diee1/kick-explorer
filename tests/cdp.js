/* Maneja una página de Edge o Chrome por el protocolo de depuración, con el mouse y el teclado simulados. Lo usan ui_test.js
   (la página en un navegador sin ventana) y vst3_test.js (la página adentro del plugin). */
"use strict";
const fs = require("fs"), path = require("path"), sleep = ms => new Promise(r => setTimeout(r, ms));

/* la dirección de la página abierta en ese puerto (espera a que aparezca) */
async function find(port){
  for(let i = 0; i < 300; i++){ try{ const t = (await (await fetch(`http://127.0.0.1:${port}/json`)).json()).find(t => t.type === "page" && t.webSocketDebuggerUrl); if(t) return t.webSocketDebuggerUrl; }catch(e){} await sleep(50); }
  throw new Error("no hay ninguna página en el puerto " + port);
}
async function connect(url, name, shots){
  const ws = new WebSocket(url); await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; });
  let id = 0; const wait = new Map(), errors = [];
  ws.onmessage = m => { const o = JSON.parse(m.data); if(o.id){ const p = wait.get(o.id); wait.delete(o.id); o.error ? p[1](new Error(o.error.message)) : p[0](o.result); }
    else if(o.method === "Runtime.exceptionThrown") errors.push(o.params.exceptionDetails.exception?.description || o.params.exceptionDetails.text); };
  const send = (method, params) => new Promise((ok, no) => { wait.set(++id, [ok, no]); ws.send(JSON.stringify({ id, method, params:params || {} })); });
  await send("Runtime.enable"); await send("Page.enable");
  const T = { name, errors, send, end:() => ws.close(),
    loaded: async () => { for(let i = 0; i < 200; i++){ const r = await send("Runtime.evaluate", { expression:'document.readyState === "complete" && typeof WAVE === "object" && !!WAVE', returnByValue:true }); if(r.result.value) return; await sleep(50); } throw new Error(name + ": la página no cargó"); },
    js: async code => { const r = await send("Runtime.evaluate", { expression:`(function(){ ${code} })()`, returnByValue:true, awaitPromise:true }); if(r.exceptionDetails) throw new Error(name + ": " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; },
    mouse: (type, x, y, o) => send("Input.dispatchMouseEvent", Object.assign({ type, x, y, button:type === "mouseMoved" && !(o && o.held) ? "none" : "left", buttons:o && o.held ? 1 : 0, clickCount:1 }, o && o.extra)),
    rect: sel => T.js(`var e = document.querySelector(${JSON.stringify(sel)}); if(!e) return null; var r = e.getBoundingClientRect(); return { x:r.left + r.width / 2, y:r.top + r.height / 2, l:r.left, w:r.width, t:r.top, h:r.height };`),
    click: async (sel, extra) => { const r = await T.rect(sel); if(!r) throw new Error(name + ": no está " + sel); await T.mouse("mouseMoved", r.x, r.y); await T.mouse("mousePressed", r.x, r.y, { extra }); await T.mouse("mouseReleased", r.x, r.y, { extra }); },
    drag: async (sel, dx, mod) => { const r = await T.rect(sel), x = r.l + r.w * .3, y = r.y, extra = { modifiers:mod || 0 }; await T.mouse("mouseMoved", x, y); await T.mouse("mousePressed", x, y, { extra });
      for(let i = 1; i <= 10; i++) await T.mouse("mouseMoved", x + dx * i / 10, y, { held:1, extra }); await T.mouse("mouseReleased", x + dx, y, { extra }); return r.w; },
    key: async (key, code, mod, txt) => { const o = { key, code:code || key, windowsVirtualKeyCode:{ Enter:13, Escape:27, z:90, y:89, " ":32 }[key] || 0, modifiers:mod || 0 }; await send("Input.dispatchKeyEvent", Object.assign({ type:txt ? "keyDown" : "rawKeyDown", text:txt }, o)); await send("Input.dispatchKeyEvent", Object.assign({ type:"keyUp" }, o)); },
    type: t => send("Input.insertText", { text:t }),
    shot: async file => { if(!shots) return; await sleep(120); const r = await send("Page.captureScreenshot", { format:"png" }); fs.mkdirSync(shots, { recursive:true }); fs.writeFileSync(path.join(shots, file + ".png"), Buffer.from(r.data, "base64")); }
  };
  return T;
}
/* cuenta lo que se comprueba y muestra solo lo que falla */
const score = { count:0, fails:0 };
function check(ok, what, extra){ score.count++; if(!ok){ score.fails++; console.log("  FALLA " + what + (extra != null ? "  → " + (typeof extra === "string" ? extra : JSON.stringify(extra)) : "")); } return ok; }
module.exports = { sleep, find, connect, check, score };
