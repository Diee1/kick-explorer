/* Tests the page (ui/kick-explorer.html) in a real browser, without a window, with simulated mouse and keyboard.
   Usage: node tests/ui_test.js [path to msedge.exe or chrome] [--shots folder]
     - it fits whole, with nothing cut off, in all three languages and at the plugin's small size
     - dragging, Shift, typing values, double click, wheel
     - padlocks: neither the mouse, nor a preset, nor paste, nor undo, nor A/B move what is locked
     - switches, key, undo and redo, A/B, your own presets, pasting recipes (the prototype's too)
     - every knob the page shows as "does nothing right now" really doesn't change the sound
     - inside the plugin (with a fake one): what it sends, what it receives and what is saved with the project
   Needs Node 22 or newer (WebSocket included). */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), { spawn } = require("child_process"), { sleep, until, find, connect, check, score } = require("./cdp.js");
const args = process.argv.slice(2), si = args.indexOf("--shots"), SHOTS = si >= 0 ? args.splice(si, 2)[1] : null;
const EXE = args[0] || ["C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe", "C:/Program Files/Microsoft/Edge/Application/msedge.exe", "C:/Program Files/Google/Chrome/Application/chrome.exe",
  "/usr/bin/google-chrome", "/usr/bin/microsoft-edge", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"].find(f => fs.existsSync(f));
if(!EXE){ console.error("can't find Edge or Chrome: pass the path"); process.exit(2); }
const PAGE = "file:///" + path.join(__dirname, "../ui/kick-explorer.html").replace(/\\/g, "/").replace(/^\//, "").replace(/ /g, "%20");

/* one browser per test, each with its own profile (clean localStorage) */
const OPEN = [], LEFT = [];     /* LEFT: profiles the browser was still holding when it closed */
async function open(name, w, h, lang, dpr, before){
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "kxui-"));
  const proc = spawn(EXE, ["--headless=new", "--disable-gpu", "--no-first-run", "--hide-scrollbars", "--mute-audio", "--disable-audio-output", "--autoplay-policy=no-user-gesture-required", "--lang=" + lang, "--user-data-dir=" + dir,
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
  T.close = async () => { if(T.closed) return; T.closed = true; try{ await Promise.race([send("Browser.close"), sleep(1500)]); }catch(e){} proc.kill(); if(proc.exitCode === null && proc.signalCode === null) await Promise.race([new Promise(r => proc.once("exit", r)), sleep(5000)]); await sleep(300); try{ fs.rmSync(dir, { recursive:true, force:true, maxRetries:10, retryDelay:200 }); }catch(e){ LEFT.push(dir); } };
  OPEN.push(T); return T;
}
const row = id => `.row[data-p="${id}"] .bar`;

/* ---- everything fits and no text is cut off ---- */
const CLIP = `var out = []; document.querySelectorAll("h1,h2,h3,.n,.val,.btn,.join>button,.opts button,.zh p,.listen button,.kread b,.kread span,#kfree,.cap span,.keys b,.keys span,.dlg p").forEach(function(e){
  if(!e.offsetParent && e.tagName !== "H1") return; if(e.scrollWidth > e.clientWidth + 1 && getComputedStyle(e).display !== "inline") out.push(e.textContent + " (" + e.scrollWidth + " in " + e.clientWidth + ")"); });
  document.querySelectorAll(".bar").forEach(function(b){ if(!b.offsetParent) return; var n = b.querySelector(".n").getBoundingClientRect(), v = b.querySelector(".val").getBoundingClientRect(); if(n.right > v.left + 1) out.push("overlap: " + b.textContent); });
  document.querySelectorAll(".box,.zone,header,footer,.bar,.seg,.krow,.kread").forEach(function(b){ if(!b.offsetParent) return; var r = b.getBoundingClientRect(); b.querySelectorAll("button,span,b,div").forEach(function(c){ if(c.closest(".menu") || !c.offsetParent || /fill|edge|ghost|mhold|mfill/.test(c.className)) return; var q = c.getBoundingClientRect(); if(q.width && (q.right > r.right + 1 || q.left < r.left - 1 || q.bottom > r.bottom + 1.5)) out.push("sticks out: " + (c.id || c.textContent.slice(0, 30) || c.className) + " of " + (b.id || b.className)); }); });
  return Array.from(new Set(out));`;
async function layout(lang, code){
  const T = await open("layout " + code, 1536, 740, lang, 1.25);
  check(await T.js("return LANG") === code, "starts in the browser's language (" + code + ")");
  await T.shot(code + "_web");
  for(const [w, h, plugin] of [[1536, 740, 0], [1151, 596, 1], [1151, 596, 0], [1920, 950, 0], [900, 406, 1]]){
    await T.send("Emulation.setDeviceMetricsOverride", { width:w, height:h, deviceScaleFactor:1.25, mobile:false });
    await T.js(`IN_PLUGIN = ${!!plugin}; build(); refresh(); fit();`); await sleep(60);
    const r = await T.js(`var m = document.querySelector("main").getBoundingClientRect(); return { b:m.bottom, r:m.right, l:m.left, z:+document.body.style.zoom, h:document.querySelector("main").offsetHeight };`);
    check(r.b <= h + 1 && r.r <= w + 1 && r.l >= -1, `${code}: fits in ${w}×${h}${plugin ? " (plugin)" : ""}`, r);
    if(w === 1151) console.log(`  ${code} ${w}×${h}${plugin ? " plugin" : " web"}: scale ${r.z.toFixed(3)}, design height ${r.h}`);
    const c = await T.js(CLIP); check(!c.length, `${code}: nothing cut off at ${w}×${h}`, c.slice(0, 8));
    if(w === 1151 && plugin) await T.shot(code + "_plugin");
  }
  /* the knobs at extreme values: the longest texts */
  await T.send("Emulation.setDeviceMetricsOverride", { width:1151, height:596, deviceScaleFactor:1.25, mobile:false });
  for(const k of ["min", "max"]) for(const key of [0, 5]){
    const c = await T.js(`IDS.forEach(function(id){ V[id] = P[id].${k}; }); V.key = ${key}; V.g_n = 4; V.cflt = ${k === "min" ? 0 : 1}; V.mon = 0; IN_PLUGIN = false; build(); refresh(); fit(); ${CLIP}`); check(!c.length, `${code}: nothing cut off with everything at ${k}, key ${key}`, c.slice(0, 8));
  }
  /* every help text fits on its line, and every language has every text */
  const long = await T.js(`IN_PLUGIN = false; build(); refresh(); fit(); var out = [], h = $("help"); function t(n, w, s){ h.textContent = ""; if(n) h.appendChild(el("b", "", n)); if(w) h.appendChild(el("em", "", w + " ")); h.appendChild(document.createTextNode(s)); if(h.scrollWidth > h.clientWidth + 1) out.push(h.textContent + " (" + h.scrollWidth + " in " + h.clientWidth + ")"); }
    IDS.concat("level").forEach(function(id){ if(L.p[id]) t(L.p[id][0], "", L.p[id][1]); }); Object.keys(L.h).forEach(function(k){ t("", "", L.h[k]); }); return out;`);
  check(!long.length, `${code}: the help texts fit on one line`, long);
  const miss = await T.js(`function keys(o, p){ var r = []; Object.keys(o).forEach(function(k){ if(o[k] && typeof o[k] === "object" && !Array.isArray(o[k])) r = r.concat(keys(o[k], p + k + ".")); else r.push(p + k + (Array.isArray(o[k]) ? "[" + o[k].length + "]" : "")); }); return r; }
    var a = keys(TXT.en, ""), b = keys(L, ""); return a.filter(function(k){ return b.indexOf(k) < 0; }).concat(b.filter(function(k){ return a.indexOf(k) < 0; }), IDS.filter(function(id){ return !L.p[id] && !/_on$|^ton$/.test(id); }));`);
  check(!miss.length, `${code}: no text is missing`, miss);
  if(code === "es"){
    await T.send("Emulation.setDeviceMetricsOverride", { width:1536, height:740, deviceScaleFactor:1.25, mobile:false });
    await T.js(`V = K.factory(); V.level = -9.8; refresh(); fit(); wake();`); await T.click("#guide"); await T.shot("es_guide"); const c = await T.js(CLIP); check(!c.length, "guide: nothing cut off", c); await T.key("Escape");
  }
  check(!T.errors.length, `${code}: no JavaScript errors`, T.errors); await T.close();
}

/* ---- the knobs with mouse and keyboard ---- */
async function knobs(){
  const T = await open("knobs", 1536, 740, "es", 1), get = id => T.js(`return V.${id}`);
  const v0 = await get("g_f"), w = await T.drag(row("g_f"), 60), v1 = await get("g_f"), u = await T.js(`return toU("g_f", ${v1}) - toU("g_f", ${v0})`);
  check(Math.abs(u - (60 - 6) / w) < .03, "dragging 60 px moves the right amount", { u, expected:54 / w, v0, v1 });
  await T.drag(row("g_f"), 60, 8); const u2 = await T.js(`return toU("g_f", V.g_f) - toU("g_f", ${v1})`); check(u2 > 0 && Math.abs(u2 - .1 * 54 / w) < .01, "with Shift, ten times finer", u2);
  await T.click(row("t2"), {}); check(await get("t2") === 47, "a single click moves nothing");
  await T.click(row("t2") + " .val"); await T.type("88,4"); await T.key("Enter"); check(await get("t2") === 88, "typing a value (88.4 in a knob with step 1 gives 88)", await get("t2"));
  await T.click(row("lp") + " .val"); await T.type("4.5k"); await T.key("Enter"); check(await get("lp") === 4500, "typing 4.5k", await get("lp"));
  await T.click(row("t2") + " .val"); await T.type("200"); await T.key("Escape"); check(await get("t2") === 88, "Escape cancels");
  await T.click(row("t2") + " .val"); await T.type("hello"); await T.key("Enter"); check(await get("t2") === 88, "a text that isn't a number changes nothing");
  const r = await T.rect(row("t2")); await T.mouse("mousePressed", r.l + 20, r.y); await T.mouse("mouseReleased", r.l + 20, r.y); await T.mouse("mousePressed", r.l + 20, r.y, { extra:{ clickCount:2 } }); await T.mouse("mouseReleased", r.l + 20, r.y, { extra:{ clickCount:2 } });
  check(await get("t2") === 47, "double click goes back to the preset", await get("t2"));
  await T.send("Input.dispatchMouseEvent", { type:"mouseWheel", x:r.l + 20, y:r.y, deltaX:0, deltaY:-100 }); check(await until(async () => await get("t2") > 47), "the wheel turns it up", await get("t2"));
  /* with a key, the start pitch is typed in real Hz and the end note is set by the key */
  await T.click(row("start") + " .val"); await T.type("300"); await T.key("Enter"); const st = await T.js(`return V.start * K.ratio(V)`); check(Math.abs(st - 300) < 1, "the start pitch you type is the one you hear", st);
  await T.drag(row("end"), 50); check(await get("end") === 49, "with a key, the end note can't be dragged");
  check((await T.js(`return $("help").textContent`)).includes("La pone la key"), "and the help line says why", await T.js(`return $("help").textContent`));
  /* key */
  await T.click('.piano button[aria-label="Sol"]'); check(await get("key") === 8 && (await T.js(`return PIANO.hz.textContent`)) === "49,0 Hz · Sol1", "playing G on the piano", await T.js(`return PIANO.hz.textContent`));
  await T.click("#kfree"); check(await get("key") === 0, "Free"); await T.click(row("end") + " .val"); await T.type("fa1"); await T.key("Enter"); check(Math.abs(await get("end") - 43.65) < .011, "typing a note (fa1)", await get("end"));
  /* undo: each gesture is one step */
  await T.js(`document.activeElement.blur()`); await T.key("z", "KeyZ", 2); check(await get("end") === 49, "Ctrl+Z", await get("end")); await T.key("y", "KeyY", 2); check(Math.abs(await get("end") - 43.65) < .011, "Ctrl+Y");
  const n = await T.js(`while(SLOT[0].hist.length) undo(); return IDS.filter(function(id){ return V[id] !== K.FACTORY[id]; });`); check(!n.length, "undoing everything goes back to the start", n);
  /* switches */
  await T.click(".blk:has(.row[data-p=tlev]) .sw"); check(await get("ton") === 1 && await get("tlev") === -6, "turning the tick on gives it a level", [await get("ton"), await get("tlev")]);
  await T.click(".blk:has(.row[data-p=tlev]) .sw"); check(await get("ton") === 0 && await get("tlev") === -6, "turning it off doesn't lose the level"); await T.drag(row("tlev"), 30); check(await get("ton") === 1, "raising the level of a block that is off turns it on");
  await T.click(".zone:has(.row[data-p=cl_lev]) .sw"); check(await get("cl_on") === 1 && await get("cl_lev") === -8, "turning the tail on"); await T.click('.row[data-p="cflt"] .opts button:nth-child(2)');
  check(await T.js(`return !!document.querySelector('${row("nhp")}').offsetParent && !document.querySelector('${row("ctone")}').offsetParent`), "the click's filter shows its two knobs");
  /* listening to one layer */
  await T.click(".listen button:nth-of-type(2)"); check(await get("mon") === 1, "listening to the knock only");
  check(await until(() => T.js(`return SOUND.L.length < SOUND.full && Math.abs(WAVE.ms - K.render(Object.assign({}, V, { mon:0 }), SR).L.length / SR * 1000) < 1e-6`)), "and the wave keeps the scale of the whole kick"); await T.shot("solo"); await T.click(".listen button:nth-of-type(2)"); check(await get("mon") === 0, "another click goes back to everything");
  check(!T.errors.length, "no JavaScript errors", T.errors); await T.close();
}

/* ---- padlocks, presets, paste, A/B ---- */
async function locks(){
  const T = await open("padlocks", 1536, 740, "es", 1), get = id => T.js(`return V.${id}`), snap = () => T.js(`return JSON.stringify(V)`);
  await T.drag(row("g_f"), 40); const gf = await get("g_f"); await T.click('.row[data-p="g_f"] .lk'); check(await T.js(`return LOCK.g_f === 1 && $("locks").textContent.trim() === "1"`), "closing a padlock");
  await T.drag(row("g_f"), -60); check(await get("g_f") === gf, "a locked knob can't be dragged"); await T.click(row("g_f") + " .val"); check(!await T.js(`return !!document.querySelector(".val input")`), "or typed in");
  const rr = await T.rect(row("dec")); for(const type of ["mousePressed", "mouseReleased"]) await T.mouse(type, rr.x, rr.y, { extra:{ button:"right" } }); check(await T.js(`return LOCK.dec === 1`), "right click closes the padlock");
  /* a whole zone: keep the transient, try other presets */
  await T.click(".zone:first-child .zh .lk"); const ids = await T.js(`return zoneIds("trans")`), before = JSON.parse(await snap());
  check(await T.js(`return zoneIds("trans").every(function(id){ return LOCK[id]; })`), "the padlock of the whole transient"); await T.shot("padlocks");
  const same = (a, b, list) => list.filter(id => a[id] !== b[id]);
  await T.click("#next"); const p2 = JSON.parse(await snap()); check(!same(before, p2, ids.concat("dec")).length, "another preset doesn't touch what is locked", same(before, p2, ids.concat("dec"))); check(await T.js(`return FACTORY.length < 2`) || same(before, p2, Object.keys(before)).length > 0, "and does change the rest");
  check(p2.key === 6, "a preset doesn't change the key");
  const all = `{"kickexplorer":1,"name":"x","params":${JSON.stringify(Object.fromEntries(Object.keys(before).filter(k => k !== "level").map(k => [k, 1])))}}`;
  await T.click("#paste"); await T.type(all); await T.click("#apply"); const p3 = JSON.parse(await snap()); check(!same(before, p3, ids.concat("dec")).length, "pasting doesn't touch what is locked"); check(p3.key === 1 && p3.hold === 1, "pasting brings the key and the rest", [p3.key, p3.hold]);
  await T.js(`undo(); undo();`); const p4 = JSON.parse(await snap()); check(!same(before, p4, ids.concat("dec")).length, "neither does undo");
  await T.click("#abB"); await T.js(`put("hold", 333)`); await T.click("#abA"); check(await get("hold") !== 333, "A/B: A is as it was"); await T.click("#abB"); check(await get("hold") === 333, "and so is B"); check(!same(before, JSON.parse(await snap()), ids).length, "A/B doesn't touch what is locked");
  await T.click("#locks"); check(await T.js(`return Object.keys(LOCK).length === 0 && $("locks").hidden`), "opening all the padlocks");
  /* recipes from the prototype */
  const older = JSON.stringify({ kickx:1, nombre:"Vieja", params:Object.assign(await T.js("var p = K.factory(); Object.keys(p).forEach(function(k){ if(/_on$/.test(k)) delete p[k]; }); return p;"), { dec:300 }) });
  await T.js(`pasteRecipe(${JSON.stringify("look at this one: " + older + " bye")})`); check(await get("dec") === 300 && await get("g_on") === 1 && await T.js(`return PRE.name`) === "Vieja", "a recipe from the prototype, with text around it"); check(!await T.js("return modified()"), "a recipe you have just pasted doesn't show as modified");
  check(await T.js(`return pasteRecipe("hello") === false && pasteRecipe('{"params":{}}') === false`), "something that isn't a recipe isn't applied");
  /* your own presets, and everything still there after a reload */
  await T.js(`put("dec", 321)`); check(await T.js("return modified()"), "moving something marks it as modified"); await T.click("#pname"); await T.shot("menu"); await T.click(".menu input"); await T.send("Input.dispatchKeyEvent", { type:"rawKeyDown", key:"a", code:"KeyA", windowsVirtualKeyCode:65, modifiers:2, commands:["selectAll"] }); await T.type("Mi kick"); await T.key("Enter", "Enter", 0, "\r");
  check(await T.js(`return USER.length === 1 && PRE.name === "Mi kick" && !modified() && $("menu").hidden`), "saving a preset", await T.js(`return [USER.length, PRE.name, modified(), $("menu").hidden]`));
  await T.js(`lockIds(["hp"], true)`); const s1 = await snap(); await T.reload();   /* right after the last change: closing the page quickly must not lose it */
  check(await snap() === s1 && await T.js(`return USER.length === 1 && PRE.name === "Mi kick" && LOCK.hp === 1`), "after a reload everything is the same");
  check(await T.js(`var p = JSON.parse(recipeText()); return p.kickexplorer === 1 && p.name === "Mi kick" && p.params.dec === 321 && p.params.g_on === 1 && !("level" in p.params) && !("mon" in p.params)`), "the copied recipe");
  check(!T.errors.length, "no JavaScript errors", T.errors); await T.close();
}

/* ---- what is shown dimmed really does nothing, and what isn't, does ---- */
async function truth(){
  const T = await open("truth", 1151, 596, "es", 1);
  const r = await T.js(`function diff(a, b){ var n = Math.max(a.L.length, b.L.length), m = 0; for(var i = 0; i < n; i++) m = Math.max(m, Math.abs((a.L[i] || 0) - (b.L[i] || 0)), Math.abs((a.R[i] || 0) - (b.R[i] || 0))); return m; }
    var bad = [], quiet = [], tried = 0, SR2 = 48000;
    var CASES = [{}, { key:0 }, { g_n:1, key:0 }, { g_noise:0, g_bend:0 }, { grit:0, mix:0 }, { mix:100 }, { g_on:0, c_on:0, p_on:0, r_on:0 }, { cl_lev:-8, tlev:0, ton:1, cflt:1 }, { s_on:0, f_on:0, m_on:0, cl_on:0 }];
    CASES.forEach(function(c, k){
      V = Object.assign(K.factory(), { cut:400, rtime:300 }, c); V.level = 0; var base = K.render(V, SR2);
      Object.keys(BLOCK_OF).concat(KEYIDS).forEach(function(id){
        if(/_on$|^ton$/.test(id) || id === "end") return; var w = why(id), shown = !((id === "ctone" || id === "cq") && V.cflt > 0) && !((id === "nhp" || id === "nlp") && V.cflt < 1); if(!shown) return;
        var p = P[id], old = V[id], d = 0; [p.min, p.max].forEach(function(v){ if(v !== old){ V[id] = v; d = Math.max(d, diff(base, K.render(V, SR2))); } }); V[id] = old; tried++;
        if(w && d > 1e-12) bad.push(k + ": " + id + " is shown as having no effect (" + w + ") and changes " + d.toExponential(1)); if(!w && d < 1e-6) quiet.push(k + ": " + id);
      });
    }); return { bad:bad, quiet:quiet, tried:tried };`);
  check(!r.bad.length, "every dimmed knob really doesn't change the sound", r.bad); console.log(`  ${r.tried} knobs tried; active ones that changed nothing: ${r.quiet.join(", ") || "none"}`);
  /* sound in the page: the hit and the loop reach the output */
  await T.js(`V = K.factory(); V.level = -9.8; changed();`); await T.click("#play"); let a; for(let i = 0; i < 80; i++){ a = await T.js(`return { t:PL.t, h:PL.hold, st:AU.ctx && AU.ctx.state, sr:SR, cost:cost }`); if(a.h > -14) break; await sleep(50); }
  check(a.st === "running" && a.h > -14 && a.h < -9, "playing makes sound, with the peak in its place", a); await T.shot("playing");
  await T.click("#loop"); const hits = await until(() => T.js(`return AU.hits.length > 2 && AU.hits.slice(-3)`)) || []; check(hits.length === 3 && Math.abs(hits[2] - hits[1] - 60 / 130) < 1e-6, "the loop plays one per beat", hits); await T.click("#loop"); console.log(`  rendering and drawing the factory kick: ${a.cost.toFixed(0)} ms`);
  const wav = await T.js(`var o = K.render(V, 48000), b = new DataView(wav24(o, 48000)), n = o.L.length, bad = 0; for(var i = 0; i < n; i += 97){ var k = 44 + i * 6, q = b.getUint8(k) | b.getUint8(k + 1) << 8 | b.getInt8(k + 2) << 16; if(Math.abs(q / 8388607 - o.L[i]) > 1e-6) bad++; } return { bad:bad, size:b.byteLength, want:44 + n * 6 }`);
  check(!wav.bad && wav.size === wav.want, "the exported WAV", wav); check(!T.errors.length, "no JavaScript errors", T.errors); await T.close();
}

/* ---- inside the plugin: a fake window.__JUCE__ that writes down what the page sends and answers like the C++ ---- */
const FAKE = `window.OUT = []; window.ON = {}; window.PROJECT = null; window.FILES = [];
  window.IN = function(n, o){ ON[n](JSON.parse(JSON.stringify(o))); };
  window.__JUCE__ = { backend:{ addEventListener:function(n, f){ ON[n] = f; }, emitEvent:function(n, o){ o = JSON.parse(JSON.stringify(o)); OUT.push([n, o]);
    if(n === "kx_ready" && PROJECT) setTimeout(function(){ IN("kx_state", PROJECT); }, 0);
    if(n === "kx_save"){ FILES = FILES.filter(function(f){ return f.file !== o.name + ".json"; }).concat({ file:o.name + ".json", text:o.text }); setTimeout(function(){ IN("kx_user", { list:FILES, saved:true }); }, 0); }
    if(n === "kx_del"){ FILES = FILES.filter(function(f){ return f.file !== o.file; }); setTimeout(function(){ IN("kx_user", { list:FILES }); }, 0); }
    if(n === "kx_list") setTimeout(function(){ IN("kx_user", { list:FILES }); }, 0); } } };`;
async function plugin(){
  const T = await open("plugin", 1150, 596, "es", 1.25, FAKE), get = id => T.js(`return V.${id}`), out = n => T.js(`var o = OUT; OUT = []; return ${n ? `o.filter(function(m){ return m[0] === "${n}"; })` : "o"};`);
  let o = await out(); check(o.map(m => m[0]).join() === "kx_strip,kx_ready" && o[0][1].drag === "Arrastrá el kick a tu DAW" && o[0][1].comma === ",", "on loading it sends the strip's texts and says it is ready", o);
  await T.js(`put("dec", 300)`); check(!(await out()).length, "it sends nothing before receiving the project");
  /* a saved project: knobs moved, a preset that isn't in the list, a padlock and the other version of the A/B */
  await T.js(`var v = K.factory(); v.dec = 450; v.key = 3; v.mon = 0; v.level = -9.8; var b = K.factory(); b.hold = 77;
    IN("kx_state", { vals:v, ui:JSON.stringify({ pre:{ name:"From Ana", params:Object.assign(K.factory(), { dec:400 }) }, lock:["g_f","bogus"], cur:1, other:{ v:b, pre:{ name:"Diee Kick", params:K.FACTORY } } }), user:[{ file:"x.json", text:"not json" }, { file:"Low.json", text:JSON.stringify({ kickexplorer:1, name:"Low", params:{ end:41 } }) }], bpm:132.5, rate:44100, hits:9, alone:false });`); await sleep(120);
  check(await T.js(`return V.dec === 450 && V.key === 3 && PRE.name === "From Ana" && modified() && LOCK.g_f === 1 && !LOCK.bogus && CUR === 1 && SLOT[0].state.v.hold === 77 && USER.length === 1 && USER[0].name === "Low" && BPM === 132.5 && SR === 44100`), "opens the project as it was", await T.js(`return [V.dec, V.key, PRE.name, Object.keys(LOCK), CUR, USER, BPM, SR]`));
  check(!(await out()).length, "and sends nothing back to the plugin"); check(await T.js(`return document.querySelectorAll(".web").length === 4 && !Array.from(document.querySelectorAll(".web")).some(function(e){ return e.offsetParent; })`), "without the web controls");
  await T.shot("es_in_plugin");
  /* a drag is a single gesture, and only what changed travels */
  await T.drag(row("t2"), 60); o = await out(); const sets = o.filter(m => m[0] === "kx_set"); check(o[0][0] === "kx_grab" && o[0][1].id === "t2" && o[o.length - 1][0] === "kx_drop" && sets.length > 2 && sets.every(m => Object.keys(m[1].vals).join() === "t2") && sets.at(-1)[1].vals.t2 === await get("t2"), "dragging a knob", o.map(m => m[0]));
  await T.click(row("t2")); check(!(await out()).length, "a single click sends nothing");
  /* the DAW moves a locked knob: it moves, it isn't sent back to the plugin and it isn't an undo step */
  const h0 = await T.js("return SLOT[CUR].hist.length"); await T.js(`IN("kx_params", { vals:{ g_f:1500.0000001, dec:200 } })`); await sleep(200);
  check(await get("g_f") === 1500 && await get("dec") === 200 && await T.js("return SLOT[CUR].hist.length") === h0 && !(await out()).length && await T.js("return !dirty"), "automation goes through the padlocks and isn't sent back"); await T.drag(row("g_f"), 40); check(await get("g_f") === 1500 && !(await out()).length, "and it is still locked for the mouse");
  /* a preset: first the knobs, then ask for it to play */
  await T.click("#next"); o = await out(); const s1 = o.findIndex(m => m[0] === "kx_set"), hear = o.findIndex(m => m[0] === "kx_hear"), ui = o.find(m => m[0] === "kx_ui"); check(s1 >= 0 && hear > s1 && !("g_f" in o[s1][1].vals) && !("key" in o[s1][1].vals) && ui && ui[1].name === "Diee Kick", "changing preset: sends the knobs (without the locked ones or the key) and then asks for it to play", o.map(m => m[0]));
  await T.click('.piano button[aria-label="Sol"]'); o = await out(); check(JSON.stringify(o.map(m => m[0])) === '["kx_set","kx_hear"]' && o[0][1].vals.key === 8, "the key too", o); await T.click("#play"); check(JSON.stringify(await out()) === '[["kx_trig",{}]]', "the Kick button");
  /* what is playing */
  await T.js(`window.TT = setInterval(function(){ window.TM = (window.TM || 0) + 33; IN("kx_play", { t:TM, pk:.5, hits:10 }); }, 33)`); await until(() => T.js("return PL.t > 150 && PL.act > .9")); const p1 = await T.js("return { t:PL.t, h:PL.hold, hit:PL.hit, act:PL.act }"); check(p1.t > 150 && Math.abs(p1.h + 6.02) < .1 && p1.hit === 10 && p1.act > .9, "the cursor and the meter follow the plugin", p1);
  await T.js(`clearInterval(TT); IN("kx_play", { t:-1, pk:0, hits:10 })`); check(await until(() => T.js("return PL.t === -1 && PL.act === 0")), "and stop with it"); await T.js(`IN("kx_host", { bpm:140, rate:96000 })`); check(await T.js("return BPM === 140 && SR === 48000"), "the song's tempo");
  /* the strip at the bottom */
  await T.js(`clearTimeout(sayT); sayT = 0; IN("kx_hint", { k:"dragwav" })`); check((await T.js(`return $("help").textContent`)).startsWith("Arrastralo a una pista"), "the help line explains the strip"); await T.js(`IN("kx_hint", { k:"level" })`); check((await T.js(`return $("help").textContent`)).startsWith("Salida"), "and the level"); await T.js(`IN("kx_hint", { k:"" }); IN("kx_wav", { ok:true, name:"Diee Kick (Fm) 1234abcd.wav" })`); check((await T.js(`return $("help").textContent`)) === "Guardado: Diee Kick (Fm) 1234abcd.wav", "reports the saved WAV");
  /* your own presets: files in the format of the presets/ folder */
  await T.js(`FILES = [{ file:"Low.json", text:JSON.stringify({ kickexplorer:1, name:"Low", author:"Ana", params:{ end:41 } }) }]; OUT = [];`); await T.click("#pname"); check(await until(() => T.js(`return USER.length === 1 && USER[0].author === "Ana" && $("menu").textContent.includes("Low")`)), "opening the menu reads the folder again");
  await T.js(`put("dec", 333); savePreset("Mío"); menu(false);`); await until(() => T.js("return USER.length === 2")); o = (await out("kx_save"))[0][1]; const f = JSON.parse(o.text);
  check(o.name === "Mío" && f.kickexplorer === 1 && f.name === "Mío" && f.params.dec === 333 && !["key", "kmode", "koct", "ktgt", "mon", "level"].some(k => k in f.params) && Object.keys(f.params).length === await T.js("return IDS.length - 5"), "saving a preset sends the file", f);
  check(await T.js(`return USER.length === 2 && !modified() && presets().filter(function(p){ return samePreset(p, PRE); }).length === 1`), "and it ends up chosen in the list"); await T.click("#pname"); await until(() => T.js(`return !!document.querySelector("#menu .cur")`)); await T.shot("es_menu_plugin"); check(await T.js(`return document.querySelectorAll("#menu .cur").length === 1 && document.querySelector("#menu .cur").textContent.includes("Mío")`), "marked in the menu");
  await T.js("OUT = []"); await T.click("#menu .it:last-of-type .del"); await until(() => T.js("return USER.length === 1")); check((await out("kx_del"))[0][1].file === "Mío.json" && await T.js("return USER.length") === 1, "deleting a preset"); await T.key("Escape");
  await T.js(`IN("kx_user", { list:FILES, saved:false })`); check((await T.js(`return $("help").textContent`)).includes("No se pudo guardar"), "if the disk refuses, it says so");
  /* closing and opening the window again: with the last things that were sent, it comes back the same */
  await T.js(`OUT = []; lockIds(["hp"], true); put("hold", 55); abGo(0); put("hold", 66); abGo(1);`); o = (await out("kx_ui")).at(-1)[1]; const st = await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name, SLOT[1 - CUR].state.v])");
  await T.send("Page.addScriptToEvaluateOnNewDocument", { source:`PROJECT = ${JSON.stringify({ vals:JSON.parse(st)[0], ui:o.ui, user:[], bpm:0, rate:48000, hits:0, alone:true })};` }); await T.reload();
  check(await until(async () => await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name, SLOT[1 - CUR].state.v])") === st), "after reopening the window everything is the same", [st.slice(0, 200), await T.js("return JSON.stringify([V, LOCK, CUR, PRE.name]).slice(0, 200)")]); check(await T.js("return BPM") === 130, "without a tempo from the host, 130");
  await out(); await T.js("document.activeElement.blur()"); await T.key(" ", "Space"); check((await out("kx_trig")).length === 1, "on its own (no DAW), the space bar plays"); await T.js("IN('kx_state', Object.assign({}, PROJECT, { alone:false }))"); await T.key(" ", "Space"); check((await out("kx_trig")).length === 0, "in a DAW it doesn't: it belongs to the DAW");
  await T.js(`IN("kx_state", { vals:K.factory(), ui:"", user:[], bpm:0, rate:0, hits:0 })`); check(await T.js(`return PRE === FACTORY[0] && !modified() && !Object.keys(LOCK).length && CUR === 0`), "a project without interface data starts clean");
  await T.js(`Array.from(document.querySelectorAll("#lang button")).find(function(b){ return b.textContent === "PT"; }).click()`); check((await out("kx_strip")).at(-1)[1].drag === "Arraste o kick para a sua DAW", "changing the language changes the strip"); await T.reload(); check(await T.js("return LANG") === "pt", "and it stays for the next time");
  check(!T.errors.length, "no JavaScript errors", T.errors); await T.close();
}

(async () => {
  /* two browsers at a time, so it doesn't choke a small computer */
  const jobs = [truth, plugin, locks, knobs, () => layout("es-AR", "es"), () => layout("en-US", "en"), () => layout("pt-BR", "pt")];
  const worker = async () => { while(jobs.length){ const job = jobs.shift(); try{ await job(); }catch(e){ check(false, "a test broke off", String(e && e.stack || e).slice(0, 600)); } } };
  await Promise.all([worker(), worker()]);
  await Promise.all(OPEN.map(T => T.close()));
  for(const dir of LEFT) for(let i = 0; ; i++){ try{ fs.rmSync(dir, { recursive:true, force:true }); break; }catch(e){ if(i === 20){ console.log("  couldn't delete " + dir + ": " + e.code); break; } await sleep(500); } }
  console.log(`${score.count} checks, ${score.fails} failures`); process.exit(score.fails ? 1 : 0);
})();
