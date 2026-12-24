/* Prueba la página (ui/kick-explorer.html) en un navegador de verdad, sin ventana, con el mouse y el teclado simulados.
   Uso: node tests/ui_test.js [ruta a msedge.exe o chrome] [--shots carpeta]
     - entra entera, sin nada cortado, en los tres idiomas y en el tamaño chico del plugin
     - arrastrar, Shift, escribir valores, doble clic, rueda
     - candados: ni el mouse, ni un preset, ni pegar, ni deshacer, ni A/B mueven lo bloqueado
     - interruptores, key, deshacer y rehacer, A/B, presets propios, pegar recetas (también las del prototipo)
     - cada perilla que la página muestra como "ahora no hace nada" de verdad no cambia el sonido
     - adentro del plugin (con un plugin de mentira): qué manda, qué recibe y qué queda guardado con el proyecto
   Necesita Node 22 o más nuevo (WebSocket incluido). */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), { spawn } = require("child_process"), { sleep, find, connect, check, score } = require("./cdp.js");
const args = process.argv.slice(2), si = args.indexOf("--shots"), SHOTS = si >= 0 ? args.splice(si, 2)[1] : null;
const EXE = args[0] || ["C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe", "C:/Program Files/Microsoft/Edge/Application/msedge.exe", "C:/Program Files/Google/Chrome/Application/chrome.exe",
  "/usr/bin/google-chrome", "/usr/bin/microsoft-edge", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"].find(f => fs.existsSync(f));
if(!EXE){ console.error("no encontré Edge ni Chrome: pasá la ruta"); process.exit(2); }
const PAGE = "file:///" + path.join(__dirname, "../ui/kick-explorer.html").replace(/\\/g, "/").replace(/^\//, "").replace(/ /g, "%20");

/* un navegador por prueba, cada uno en su perfil (localStorage limpio) */
const OPEN = [];
async function open(name, w, h, lang, dpr, before){
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "kxui-"));
  const proc = spawn(EXE, ["--headless=new", "--disable-gpu", "--no-first-run", "--hide-scrollbars", "--mute-audio", "--autoplay-policy=no-user-gesture-required", "--lang=" + lang, "--user-data-dir=" + dir,
    "--remote-debugging-port=0", "--window-size=" + w + "," + h, "about:blank"], { stdio:"ignore" });
  const pf = path.join(dir, "DevToolsActivePort");
  for(let i = 0; i < 200 && !(fs.existsSync(pf) && fs.readFileSync(pf, "utf8").includes("\n")); i++) await sleep(50);
  const port = fs.readFileSync(pf, "utf8").split("\n")[0].trim();
  const T = await connect(await find(port), name, SHOTS), { send } = T;
  await send("Emulation.setDeviceMetricsOverride", { width:w, height:h, deviceScaleFactor:dpr || 1, mobile:false });
  await send("Emulation.setLocaleOverride", { locale:lang });
  if(before) await send("Page.addScriptToEvaluateOnNewDocument", { source:before });
  await send("Page.navigate", { url:PAGE });
  await T.loaded();
  T.close = async () => { if(T.closed) return; T.closed = true; try{ await Promise.race([send("Browser.close"), sleep(1500)]); }catch(e){} proc.kill(); await sleep(300); try{ fs.rmSync(dir, { recursive:true, force:true, maxRetries:5, retryDelay:200 }); }catch(e){} };
  OPEN.push(T); return T;
}
const row = id => `.row[data-p="${id}"] .bar`;

/* ---- entra todo y no hay textos cortados ---- */
const CLIP = `var out = []; document.querySelectorAll("h1,h2,h3,.n,.val,.btn,.join>button,.opts button,.zh p,.listen button,.kread b,.kread span,#kfree,.cap span,.keys b,.keys span,.dlg p").forEach(function(e){
  if(!e.offsetParent && e.tagName !== "H1") return; if(e.scrollWidth > e.clientWidth + 1 && getComputedStyle(e).display !== "inline") out.push(e.textContent + " (" + e.scrollWidth + " en " + e.clientWidth + ")"); });
  document.querySelectorAll(".bar").forEach(function(b){ if(!b.offsetParent) return; var n = b.querySelector(".n").getBoundingClientRect(), v = b.querySelector(".val").getBoundingClientRect(); if(n.right > v.left + 1) out.push("se pisan: " + b.textContent); });
  document.querySelectorAll(".box,.zone,header,footer,.bar,.seg,.krow,.kread").forEach(function(b){ if(!b.offsetParent) return; var r = b.getBoundingClientRect(); b.querySelectorAll("button,span,b,div").forEach(function(c){ if(c.closest(".menu") || !c.offsetParent || /fill|edge|ghost|mhold|mfill/.test(c.className)) return; var q = c.getBoundingClientRect(); if(q.width && (q.right > r.right + 1 || q.left < r.left - 1 || q.bottom > r.bottom + 1.5)) out.push("se sale: " + (c.id || c.textContent.slice(0, 30) || c.className) + " de " + (b.id || b.className)); }); });
  return Array.from(new Set(out));`;
async function layout(lang, code){
  const T = await open("diseño " + code, 1536, 740, lang, 1.25);
  check(await T.js("return LANG") === code, "arranca en el idioma del navegador (" + code + ")");
  await T.shot(code + "_web");
  for(const [w, h, plugin] of [[1536, 740, 0], [1151, 596, 1], [1151, 596, 0], [1920, 950, 0], [900, 406, 1]]){
    await T.send("Emulation.setDeviceMetricsOverride", { width:w, height:h, deviceScaleFactor:1.25, mobile:false });
    await T.js(`IN_PLUGIN = ${!!plugin}; build(); refresh(); fit();`); await sleep(60);
    const r = await T.js(`var m = document.querySelector("main").getBoundingClientRect(); return { b:m.bottom, r:m.right, l:m.left, z:+document.body.style.zoom, h:document.querySelector("main").offsetHeight };`);
    check(r.b <= h + 1 && r.r <= w + 1 && r.l >= -1, `${code}: entra en ${w}×${h}${plugin ? " (plugin)" : ""}`, r);
    if(w === 1151) console.log(`  ${code} ${w}×${h}${plugin ? " plugin" : " web"}: escala ${r.z.toFixed(3)}, alto de diseño ${r.h}`);
    const c = await T.js(CLIP); check(!c.length, `${code}: nada cortado en ${w}×${h}`, c.slice(0, 8));
    if(w === 1151 && plugin) await T.shot(code + "_plugin");
  }
  /* las perillas en valores extremos: los textos más largos */
  await T.send("Emulation.setDeviceMetricsOverride", { width:1151, height:596, deviceScaleFactor:1.25, mobile:false });
  for(const k of ["min", "max"]) for(const key of [0, 5]){
    const c = await T.js(`IDS.forEach(function(id){ V[id] = P[id].${k}; }); V.key = ${key}; V.g_n = 4; V.cflt = ${k === "min" ? 0 : 1}; V.mon = 0; IN_PLUGIN = false; build(); refresh(); fit(); ${CLIP}`); check(!c.length, `${code}: nada cortado con todo al ${k}, key ${key}`, c.slice(0, 8));
  }
  /* todas las ayudas entran en su renglón (con la advertencia más larga adelante) y todos los idiomas tienen todo */
  const long = await T.js(`IN_PLUGIN = false; build(); refresh(); fit(); var out = [], h = $("help"); function t(n, w, s){ h.textContent = ""; if(n) h.appendChild(el("b", "", n)); if(w) h.appendChild(el("em", "", w + " ")); h.appendChild(document.createTextNode(s)); if(h.scrollWidth > h.clientWidth + 1) out.push(h.textContent + " (" + h.scrollWidth + " en " + h.clientWidth + ")"); }
    IDS.concat("level").forEach(function(id){ if(L.p[id]) t(L.p[id][0], "", L.p[id][1]); }); Object.keys(L.h).forEach(function(k){ t("", "", L.h[k]); }); return out;`);
  check(!long.length, `${code}: las ayudas entran en un renglón`, long);
  const miss = await T.js(`function keys(o, p){ var r = []; Object.keys(o).forEach(function(k){ if(o[k] && typeof o[k] === "object" && !Array.isArray(o[k])) r = r.concat(keys(o[k], p + k + ".")); else r.push(p + k + (Array.isArray(o[k]) ? "[" + o[k].length + "]" : "")); }); return r; }
    var a = keys(TXT.en, ""), b = keys(L, ""); return a.filter(function(k){ return b.indexOf(k) < 0; }).concat(b.filter(function(k){ return a.indexOf(k) < 0; }), IDS.filter(function(id){ return !L.p[id] && !/_on$|^ton$/.test(id); }));`);
  check(!miss.length, `${code}: no falta ningún texto`, miss);
  if(code === "es"){
    await T.send("Emulation.setDeviceMetricsOverride", { width:1536, height:740, deviceScaleFactor:1.25, mobile:false });
    await T.js(`V = K.fabrica(); V.level = -9.8; refresh(); fit(); wake();`); await T.click("#guide"); await T.shot("es_guia"); const c = await T.js(CLIP); check(!c.length, "guía sin cortes", c); await T.key("Escape");
  }
  check(!T.errors.length, `${code}: sin errores de JavaScript`, T.errors); await T.close();
}

/* ---- las perillas con el mouse y el teclado ---- */
async function knobs(){
  const T = await open("perillas", 1536, 740, "es", 1), get = id => T.js(`return V.${id}`);
  const v0 = await get("g_f"), w = await T.drag(row("g_f"), 60), v1 = await get("g_f"), u = await T.js(`return toU("g_f", ${v1}) - toU("g_f", ${v0})`);
  check(Math.abs(u - (60 - 6) / w) < .03, "arrastrar 60 px mueve lo que corresponde", { u, esperado:54 / w, v0, v1 });
  await T.drag(row("g_f"), 60, 8); const u2 = await T.js(`return toU("g_f", V.g_f) - toU("g_f", ${v1})`); check(u2 > 0 && Math.abs(u2 - .1 * 54 / w) < .01, "con Shift, diez veces más fino", u2);
  await T.click(row("t2"), {}); check(await get("t2") === 47, "un clic solo no mueve nada");
  await T.click(row("t2") + " .val"); await T.type("88,4"); await T.key("Enter"); check(await get("t2") === 88, "escribir un valor (88,4 en una perilla de paso 1 da 88)", await get("t2"));
  await T.click(row("lp") + " .val"); await T.type("4.5k"); await T.key("Enter"); check(await get("lp") === 4500, "escribir 4.5k", await get("lp"));
  await T.click(row("t2") + " .val"); await T.type("200"); await T.key("Escape"); check(await get("t2") === 88, "Escape cancela");
  await T.click(row("t2") + " .val"); await T.type("hola"); await T.key("Enter"); check(await get("t2") === 88, "un texto que no es un número no cambia nada");
  const r = await T.rect(row("t2")); await T.mouse("mousePressed", r.l + 20, r.y); await T.mouse("mouseReleased", r.l + 20, r.y); await T.mouse("mousePressed", r.l + 20, r.y, { extra:{ clickCount:2 } }); await T.mouse("mouseReleased", r.l + 20, r.y, { extra:{ clickCount:2 } });
  check(await get("t2") === 47, "doble clic vuelve al preset", await get("t2"));
  await T.send("Input.dispatchMouseEvent", { type:"mouseWheel", x:r.l + 20, y:r.y, deltaX:0, deltaY:-100 }); await sleep(80); check(await get("t2") > 47, "la rueda sube", await get("t2"));
  /* con key, el tono inicial se escribe en Hz de verdad y la nota final la pone la key */
  await T.click(row("start") + " .val"); await T.type("300"); await T.key("Enter"); const st = await T.js(`return V.start * K.ratio(V)`); check(Math.abs(st - 300) < 1, "el tono inicial escrito es el que suena", st);
  await T.drag(row("end"), 50); check(await get("end") === 49, "con key, la nota final no se arrastra");
  check((await T.js(`return $("help").textContent`)).includes("La pone la key"), "y la ayuda dice por qué", await T.js(`return $("help").textContent`));
  /* key */
  await T.click('.piano button[aria-label="Sol"]'); check(await get("key") === 8 && (await T.js(`return PIANO.hz.textContent`)) === "49,0 Hz · Sol1", "tocar Sol en el piano", await T.js(`return PIANO.hz.textContent`));
  await T.click("#kfree"); check(await get("key") === 0, "Libre"); await T.click(row("end") + " .val"); await T.type("fa1"); await T.key("Enter"); check(Math.abs(await get("end") - 43.65) < .011, "escribir una nota (fa1)", await get("end"));
  /* deshacer: cada gesto es un paso */
  await T.js(`document.activeElement.blur()`); await T.key("z", "KeyZ", 2); check(await get("end") === 49, "Ctrl+Z", await get("end")); await T.key("y", "KeyY", 2); check(Math.abs(await get("end") - 43.65) < .011, "Ctrl+Y");
  const n = await T.js(`while(SLOT[0].hist.length) undo(); return IDS.filter(function(id){ return V[id] !== K.FABRICA[id]; });`); check(!n.length, "deshacer todo vuelve al principio", n);
  /* interruptores */
  await T.click(".blk:has(.row[data-p=tlev]) .sw"); check(await get("ton") === 1 && await get("tlev") === -6, "prender el tick le pone nivel", [await get("ton"), await get("tlev")]);
  await T.click(".blk:has(.row[data-p=tlev]) .sw"); check(await get("ton") === 0 && await get("tlev") === -6, "apagarlo no pierde el nivel"); await T.drag(row("tlev"), 30); check(await get("ton") === 1, "subir el nivel de un bloque apagado lo prende");
  await T.click(".zone:has(.row[data-p=cl_lev]) .sw"); check(await get("cl_on") === 1 && await get("cl_lev") === -8, "prender la cola"); await T.click('.row[data-p="cflt"] .opts button:nth-child(2)');
  check(await T.js(`return !!document.querySelector('${row("nhp")}').offsetParent && !document.querySelector('${row("ctone")}').offsetParent`), "el filtro del click muestra sus dos perillas");
  /* escuchar una capa */
  await T.click(".listen button:nth-of-type(2)"); check(await get("mon") === 1, "escuchar solo el golpe"); await sleep(200);
  check(await T.js(`return SOUND.L.length < SOUND.full && Math.abs(WAVE.ms - K.render(Object.assign({}, V, { mon:0 }), SR).L.length / SR * 1000) < 1e-6`), "y la onda sigue en la escala del kick entero"); await T.shot("solo"); await T.click(".listen button:nth-of-type(2)"); check(await get("mon") === 0, "otro clic vuelve a todo");
  check(!T.errors.length, "sin errores de JavaScript", T.errors); await T.close();
}

/* ---- candados, presets, pegar, A/B ---- */
async function locks(){
  const T = await open("candados", 1536, 740, "es", 1), get = id => T.js(`return V.${id}`), snap = () => T.js(`return JSON.stringify(V)`);
  await T.drag(row("g_f"), 40); const gf = await get("g_f"); await T.click('.row[data-p="g_f"] .lk'); check(await T.js(`return LOCK.g_f === 1 && $("locks").textContent.trim() === "1"`), "cerrar un candado");
  await T.drag(row("g_f"), -60); check(await get("g_f") === gf, "bloqueada no se arrastra"); await T.click(row("g_f") + " .val"); check(!await T.js(`return !!document.querySelector(".val input")`), "ni se escribe");
  const rr = await T.rect(row("dec")); for(const type of ["mousePressed", "mouseReleased"]) await T.mouse(type, rr.x, rr.y, { extra:{ button:"right" } }); check(await T.js(`return LOCK.dec === 1`), "clic derecho cierra el candado");
  /* zona entera: transiente fijo, probar otros presets */
  await T.click(".zone:first-child .zh .lk"); const ids = await T.js(`return zoneIds("trans")`), before = JSON.parse(await snap());
  check(await T.js(`return zoneIds("trans").every(function(id){ return LOCK[id]; })`), "candado del transiente entero"); await T.shot("candados");
  const same = (a, b, list) => list.filter(id => a[id] !== b[id]);
  await T.click("#next"); const p2 = JSON.parse(await snap()); check(!same(before, p2, ids.concat("dec")).length, "otro preset no toca lo bloqueado", same(before, p2, ids.concat("dec"))); check(await T.js(`return FACTORY.length < 2`) || same(before, p2, Object.keys(before)).length > 0, "y sí cambia el resto");
  check(p2.key === 6, "un preset no cambia la key");
  const all = `{"kickexplorer":1,"name":"x","params":${JSON.stringify(Object.fromEntries(Object.keys(before).filter(k => k !== "level").map(k => [k, 1])))}}`;
  await T.click("#paste"); await T.type(all); await T.click("#apply"); const p3 = JSON.parse(await snap()); check(!same(before, p3, ids.concat("dec")).length, "pegar no toca lo bloqueado"); check(p3.key === 1 && p3.hold === 1, "pegar trae la key y el resto", [p3.key, p3.hold]);
  await T.js(`undo(); undo();`); const p4 = JSON.parse(await snap()); check(!same(before, p4, ids.concat("dec")).length, "deshacer tampoco");
  await T.click("#abB"); await T.js(`put("hold", 333)`); await T.click("#abA"); check(await get("hold") !== 333, "A/B: A sigue como estaba"); await T.click("#abB"); check(await get("hold") === 333, "y B también"); check(!same(before, JSON.parse(await snap()), ids).length, "A/B no toca lo bloqueado");
  await T.click("#locks"); check(await T.js(`return Object.keys(LOCK).length === 0 && $("locks").hidden`), "abrir todos los candados");
  /* recetas del prototipo y de antes */
  const vieja = JSON.stringify({ kickx:1, nombre:"Vieja", params:Object.assign(await T.js("var p = K.fabrica(); Object.keys(p).forEach(function(k){ if(/_on$/.test(k)) delete p[k]; }); return p;"), { dec:300 }) });
  await T.js(`pasteRecipe(${JSON.stringify("mirá esta: " + vieja + " fin")})`); check(await get("dec") === 300 && await get("g_on") === 1 && await T.js(`return PRE.name`) === "Vieja", "una receta del prototipo, con texto alrededor"); check(!await T.js("return modified()"), "recién pegada no figura como modificada");
  check(await T.js(`return pasteRecipe("hola") === false && pasteRecipe('{"params":{}}') === false`), "algo que no es una receta no se aplica");
  /* presets propios y que quede todo al recargar */
  await T.js(`put("dec", 321)`); check(await T.js("return modified()"), "mover algo lo marca como modificado"); await T.click("#pname"); await T.shot("menu"); await T.click(".menu input"); await T.send("Input.dispatchKeyEvent", { type:"rawKeyDown", key:"a", code:"KeyA", windowsVirtualKeyCode:65, modifiers:2, commands:["selectAll"] }); await T.type("Mi kick"); await T.key("Enter", "Enter", 0, "\r");
  check(await T.js(`return USER.length === 1 && PRE.name === "Mi kick" && !modified() && $("menu").hidden`), "guardar un preset", await T.js(`return [USER.length, PRE.name, modified(), $("menu").hidden]`));
  await T.js(`lockIds(["hp"], true)`); await sleep(400); const s1 = await snap(); await T.send("Page.reload"); await sleep(200); await T.loaded(); check(await snap() === s1 && await T.js(`return USER.length === 1 && PRE.name === "Mi kick" && LOCK.hp === 1`), "al recargar sigue todo igual");
  check(await T.js(`var p = JSON.parse(recipeText()); return p.kickexplorer === 1 && p.name === "Mi kick" && p.params.dec === 321 && p.params.g_on === 1 && !("level" in p.params) && !("mon" in p.params)`), "la receta copiada");
  check(!T.errors.length, "sin errores de JavaScript", T.errors); await T.close();
}

/* ---- lo que se muestra atenuado de verdad no hace nada, y lo que no, sí ---- */
async function truth(){
  const T = await open("verdad", 1151, 596, "es", 1);
  const r = await T.js(`function diff(a, b){ var n = Math.max(a.L.length, b.L.length), m = 0; for(var i = 0; i < n; i++) m = Math.max(m, Math.abs((a.L[i] || 0) - (b.L[i] || 0)), Math.abs((a.R[i] || 0) - (b.R[i] || 0))); return m; }
    var bad = [], quiet = [], tried = 0, SR2 = 48000;
    var CASES = [{}, { key:0 }, { g_n:1, key:0 }, { g_noise:0, g_bend:0 }, { grit:0, mix:0 }, { mix:100 }, { g_on:0, c_on:0, p_on:0, r_on:0 }, { cl_lev:-8, tlev:0, ton:1, cflt:1 }, { s_on:0, f_on:0, m_on:0, cl_on:0 }];
    CASES.forEach(function(c, k){
      V = Object.assign(K.fabrica(), { cut:400, rtime:300 }, c); V.level = 0; var base = K.render(V, SR2);
      Object.keys(BLOCK_OF).concat(KEYIDS).forEach(function(id){
        if(/_on$|^ton$/.test(id) || id === "end") return; var w = why(id), shown = !((id === "ctone" || id === "cq") && V.cflt > 0) && !((id === "nhp" || id === "nlp") && V.cflt < 1); if(!shown) return;
        var p = P[id], old = V[id], d = 0; [p.min, p.max].forEach(function(v){ if(v !== old){ V[id] = v; d = Math.max(d, diff(base, K.render(V, SR2))); } }); V[id] = old; tried++;
        if(w && d > 1e-12) bad.push(k + ": " + id + " figura sin efecto (" + w + ") y cambia " + d.toExponential(1)); if(!w && d < 1e-6) quiet.push(k + ": " + id);
      });
    }); return { bad:bad, quiet:quiet, tried:tried };`);
  check(!r.bad.length, "toda perilla atenuada de verdad no cambia el sonido", r.bad); console.log(`  ${r.tried} perillas probadas; activas que no cambiaron nada: ${r.quiet.join(", ") || "ninguna"}`);
  /* el sonido en la página: el golpe y el loop llegan a la salida */
  await T.js(`V = K.fabrica(); V.level = -9.8; changed();`); await T.click("#play"); let a; for(let i = 0; i < 80; i++){ a = await T.js(`return { t:PL.t, h:PL.hold, st:AU.ctx && AU.ctx.state, sr:SR, cost:cost }`); if(a.h > -14) break; await sleep(50); }
  check(a.st === "running" && a.h > -14 && a.h < -9, "tocar suena, con el pico en su lugar", a); await T.shot("sonando");
  await T.click("#loop"); await sleep(1200); const hits = await T.js(`return AU.hits.slice(-3)`); check(hits.length === 3 && Math.abs(hits[2] - hits[1] - 60 / 130) < 1e-6, "el loop toca una por negra", hits); await T.click("#loop"); console.log(`  calcular y dibujar el kick de fábrica: ${a.cost.toFixed(0)} ms`);
  const wav = await T.js(`var o = K.render(V, 48000), b = new DataView(wav24(o, 48000)), n = o.L.length, bad = 0; for(var i = 0; i < n; i += 97){ var k = 44 + i * 6, q = b.getUint8(k) | b.getUint8(k + 1) << 8 | b.getInt8(k + 2) << 16; if(Math.abs(q / 8388607 - o.L[i]) > 1e-6) bad++; } return { bad:bad, size:b.byteLength, want:44 + n * 6 }`);
  check(!wav.bad && wav.size === wav.want, "el WAV exportado", wav); check(!T.errors.length, "sin errores de JavaScript", T.errors); await T.close();
}

/* ---- adentro del plugin: window.__JUCE__ de mentira que anota lo que manda la página y le contesta como el C++ ---- */
const FAKE = `window.OUT = []; window.ON = {}; window.PROJECT = null; window.FILES = [];
  window.IN = function(n, o){ ON[n](JSON.parse(JSON.stringify(o))); };
  window.__JUCE__ = { backend:{ addEventListener:function(n, f){ ON[n] = f; }, emitEvent:function(n, o){ o = JSON.parse(JSON.stringify(o)); OUT.push([n, o]);
    if(n === "kx_ready" && PROJECT) setTimeout(function(){ IN("kx_state", PROJECT); }, 0);
    if(n === "kx_save"){ FILES = FILES.filter(function(f){ return f.file !== o.name + ".json"; }).concat({ file:o.name + ".json", text:o.text }); setTimeout(function(){ IN("kx_user", { list:FILES, saved:true }); }, 0); }
    if(n === "kx_del"){ FILES = FILES.filter(function(f){ return f.file !== o.file; }); setTimeout(function(){ IN("kx_user", { list:FILES }); }, 0); }
    if(n === "kx_list") setTimeout(function(){ IN("kx_user", { list:FILES }); }, 0); } } };`;
async function plugin(){
  const T = await open("plugin", 1150, 596, "es", 1.25, FAKE), get = id => T.js(`return V.${id}`), out = n => T.js(`var o = OUT; OUT = []; return ${n ? `o.filter(function(m){ return m[0] === "${n}"; })` : "o"};`);
  let o = await out(); check(o.map(m => m[0]).join() === "kx_strip,kx_ready" && o[0][1].drag === "Arrastrá el kick a tu DAW" && o[0][1].comma === ",", "al cargar manda los textos de la franja y avisa que está lista", o);
  await T.js(`put("dec", 300)`); check(!(await out()).length, "antes de recibir el proyecto no manda nada");
  /* un proyecto guardado: perillas movidas, un preset que no está en la lista, un candado y la otra versión del A/B */
  await T.js(`var v = K.fabrica(); v.dec = 450; v.key = 3; v.mon = 0; v.level = -9.8; var b = K.fabrica(); b.hold = 77;
    IN("kx_state", { vals:v, ui:JSON.stringify({ pre:{ name:"De Ana", params:Object.assign(K.fabrica(), { dec:400 }) }, lock:["g_f","nada"], cur:1, other:{ v:b, pre:{ name:"Diee Kick", params:K.FABRICA } } }), user:[{ file:"x.json", text:"no es json" }, { file:"Bajo.json", text:JSON.stringify({ kickexplorer:1, name:"Bajo", params:{ end:41 } }) }], bpm:132.5, rate:44100, hits:9, alone:false });`); await sleep(120);
  check(await T.js(`return V.dec === 450 && V.key === 3 && PRE.name === "De Ana" && modified() && LOCK.g_f === 1 && !LOCK.nada && CUR === 1 && SLOT[0].state.v.hold === 77 && USER.length === 1 && USER[0].name === "Bajo" && BPM === 132.5 && SR === 44100`), "abre el proyecto como estaba", await T.js(`return [V.dec, V.key, PRE.name, Object.keys(LOCK), CUR, USER, BPM, SR]`));
  check(!(await out()).length, "y no le devuelve nada al plugin"); check(await T.js(`return document.querySelectorAll(".web").length === 4 && !Array.from(document.querySelectorAll(".web")).some(function(e){ return e.offsetParent; })`), "sin los controles de la web");
  await T.shot("es_en_el_plugin");
  /* arrastrar es un solo gesto, y solo viaja lo que cambió */
  await T.drag(row("t2"), 60); o = await out(); const sets = o.filter(m => m[0] === "kx_set"); check(o[0][0] === "kx_grab" && o[0][1].id === "t2" && o[o.length - 1][0] === "kx_drop" && sets.length > 2 && sets.every(m => Object.keys(m[1].vals).join() === "t2") && sets.at(-1)[1].vals.t2 === await get("t2"), "arrastrar una perilla", o.map(m => m[0]));
  await T.click(row("t2")); check(!(await out()).length, "un clic solo no manda nada");
  /* el DAW mueve una perilla con candado: se mueve, no vuelve al plugin y no es un paso de deshacer */
  const h0 = await T.js("return SLOT[CUR].hist.length"); await T.js(`IN("kx_params", { vals:{ g_f:1500.0000001, dec:200 } })`); await sleep(200);
  check(await get("g_f") === 1500 && await get("dec") === 200 && await T.js("return SLOT[CUR].hist.length") === h0 && !(await out()).length && await T.js("return !dirty"), "la automatización pasa los candados y no se devuelve"); await T.drag(row("g_f"), 40); check(await get("g_f") === 1500 && !(await out()).length, "y con el mouse sigue bloqueada");
  /* un preset: primero las perillas, después pedir que suene */
  await T.click("#next"); o = await out(); const s1 = o.findIndex(m => m[0] === "kx_set"), hear = o.findIndex(m => m[0] === "kx_hear"), ui = o.find(m => m[0] === "kx_ui"); check(s1 >= 0 && hear > s1 && !("g_f" in o[s1][1].vals) && !("key" in o[s1][1].vals) && ui && ui[1].name === "Diee Kick", "cambiar de preset: manda las perillas (sin las bloqueadas ni la key) y después pide que suene", o.map(m => m[0]));
  await T.click('.piano button[aria-label="Sol"]'); o = await out(); check(JSON.stringify(o.map(m => m[0])) === '["kx_set","kx_hear"]' && o[0][1].vals.key === 8, "la key también", o); await T.click("#play"); check(JSON.stringify(await out()) === '[["kx_trig",{}]]', "el botón Kick");
  /* lo que suena */
  await T.js(`window.TT = setInterval(function(){ window.TM = (window.TM || 0) + 33; IN("kx_play", { t:TM, pk:.5, hits:10 }); }, 33)`); await sleep(300); const p1 = await T.js("return { t:PL.t, h:PL.hold, hit:PL.hit, act:PL.act }"); check(p1.t > 150 && p1.t < 600 && Math.abs(p1.h + 6.02) < .1 && p1.hit === 10 && p1.act > .9, "el cursor y el medidor siguen al plugin", p1);
  await T.js(`clearInterval(TT); IN("kx_play", { t:-1, pk:0, hits:10 })`); await sleep(700); check(await T.js("return PL.t === -1 && PL.act === 0"), "y paran con él"); await T.js(`IN("kx_host", { bpm:140, rate:96000 })`); check(await T.js("return BPM === 140 && SR === 48000"), "el tempo del tema");
  /* la franja de abajo */
  await T.js(`clearTimeout(sayT); sayT = 0; IN("kx_hint", { k:"dragwav" })`); check((await T.js(`return $("help").textContent`)).startsWith("Arrastralo a una pista"), "la ayuda explica la franja"); await T.js(`IN("kx_hint", { k:"level" })`); check((await T.js(`return $("help").textContent`)).startsWith("Salida"), "y el nivel"); await T.js(`IN("kx_hint", { k:"" }); IN("kx_wav", { ok:true, name:"Diee Kick (Fm) 1234abcd.wav" })`); check((await T.js(`return $("help").textContent`)) === "Guardado: Diee Kick (Fm) 1234abcd.wav", "avisa el WAV guardado");
  /* presets propios: archivos con el formato de la carpeta presets/ */
  await T.js(`FILES = [{ file:"Bajo.json", text:JSON.stringify({ kickexplorer:1, name:"Bajo", author:"Ana", params:{ end:41 } }) }]; OUT = [];`); await T.click("#pname"); await sleep(60); check(await T.js(`return USER.length === 1 && USER[0].author === "Ana" && $("menu").textContent.includes("Bajo")`), "abrir el menú relee la carpeta");
  await T.js(`put("dec", 333); savePreset("Mío"); menu(false);`); await sleep(60); o = (await out("kx_save"))[0][1]; const f = JSON.parse(o.text);
  check(o.name === "Mío" && f.kickexplorer === 1 && f.name === "Mío" && f.params.dec === 333 && !["key", "kmode", "koct", "ktgt", "mon", "level"].some(k => k in f.params) && Object.keys(f.params).length === await T.js("return IDS.length - 5"), "guardar un preset manda el archivo", f);
  check(await T.js(`return USER.length === 2 && !modified() && presets().filter(function(p){ return samePreset(p, PRE); }).length === 1`), "y queda elegido en la lista"); await T.click("#pname"); await sleep(60); await T.shot("es_menu_plugin"); check(await T.js(`return document.querySelectorAll("#menu .cur").length === 1 && document.querySelector("#menu .cur").textContent.includes("Mío")`), "marcado en el menú");
  await T.js("OUT = []"); await T.click("#menu .it:last-of-type .del"); await sleep(60); check((await out("kx_del"))[0][1].file === "Mío.json" && await T.js("return USER.length") === 1, "borrar un preset"); await T.key("Escape");
  await T.js(`IN("kx_user", { list:FILES, saved:false })`); check((await T.js(`return $("help").textContent`)).includes("No se pudo guardar"), "si el disco no deja, avisa");
  /* cerrar y volver a abrir la ventana: con lo último que se mandó, queda igual */
  await T.js(`OUT = []; lockIds(["hp"], true); put("hold", 55); abGo(0); put("hold", 66); abGo(1);`); o = (await out("kx_ui")).at(-1)[1]; const st = await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name, SLOT[1 - CUR].state.v])");
  await T.send("Page.addScriptToEvaluateOnNewDocument", { source:`PROJECT = ${JSON.stringify({ vals:JSON.parse(st)[0], ui:o.ui, user:[], bpm:0, rate:48000, hits:0, alone:true })};` }); await T.send("Page.reload"); await sleep(200); await T.loaded(); await sleep(100);
  check(await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name, SLOT[1 - CUR].state.v])") === st, "al reabrir la ventana queda todo igual", [st.slice(0, 200), await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name]).slice(0, 200)")]); check(await T.js("return BPM") === 130, "sin tempo del host, 130");
  await out(); await T.js("document.activeElement.blur()"); await T.key(" ", "Space"); check((await out("kx_trig")).length === 1, "suelto (sin DAW), la barra espaciadora toca"); await T.js("IN('kx_state', Object.assign({}, PROJECT, { alone:false }))"); await T.key(" ", "Space"); check((await out("kx_trig")).length === 0, "en el DAW no: es del DAW");
  await T.js(`IN("kx_state", { vals:K.fabrica(), ui:"", user:[], bpm:0, rate:0, hits:0 })`); check(await T.js(`return PRE === FACTORY[0] && !modified() && !Object.keys(LOCK).length && CUR === 0`), "un proyecto sin datos de la interfaz arranca limpio");
  await T.js(`Array.from(document.querySelectorAll("#lang button")).find(function(b){ return b.textContent === "PT"; }).click()`); check((await out("kx_strip")).at(-1)[1].drag === "Arraste o kick para a sua DAW", "cambiar el idioma cambia la franja"); await T.send("Page.reload"); await sleep(200); await T.loaded(); check(await T.js("return LANG") === "pt", "y queda para la próxima");
  check(!T.errors.length, "sin errores de JavaScript", T.errors); await T.close();
}

(async () => {
  const jobs = [layout("es-AR", "es"), layout("en-US", "en"), layout("pt-BR", "pt"), knobs(), locks(), truth(), plugin()];
  (await Promise.allSettled(jobs)).forEach(r => { if(r.status === "rejected") check(false, "una prueba se cortó", String(r.reason && r.reason.stack || r.reason).slice(0, 600)); });
  await Promise.all(OPEN.map(T => T.close()));
  console.log(`${score.count} comprobaciones, ${score.fails} fallas`); process.exit(score.fails ? 1 : 0);
})();
