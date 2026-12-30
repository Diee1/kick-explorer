/* The finished plugin with its real window: kx_plugintest loads the .vst3 the way a DAW does, with audio running, and this test
   drives the page inside with clicks and looks at what reaches the other side.
   Usage: node tests/vst3_test.js path/to/kx_plugintest.exe "path/to/Kick Explorer.vst3" [--shots folder]
   Everything it saves (presets, WAVs, settings) goes to a temporary folder: it doesn't touch anything in your Documents. */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), net = require("net"), { spawn, spawnSync } = require("child_process"), { sleep, until, find, connect, check, score } = require("./cdp.js");
const args = process.argv.slice(2), si = args.indexOf("--shots"), SHOTS = si >= 0 ? path.resolve(args.splice(si, 2)[1]) : null, [EXE, VST3] = args;
if(!EXE || !VST3){ console.error('usage: node tests/vst3_test.js kx_plugintest.exe "Kick Explorer.vst3"'); process.exit(2); }
const RUNTIME = "\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";                                 /* how Microsoft says to detect the WebView2 runtime */
if(!["HKLM\\SOFTWARE\\WOW6432Node", "HKLM\\SOFTWARE", "HKCU\\Software"].some(k => spawnSync("reg", ["query", k + RUNTIME, "/v", "pv"]).status === 0)){ console.log("skipped: the WebView2 runtime isn't installed"); process.exit(2); }
const HOME = fs.mkdtempSync(path.join(os.tmpdir(), "kx José ñandú ")), PRESETS = path.join(HOME, "Documents", "Presets"), DOCS = path.join(HOME, "Documents");
const freePort = () => new Promise(ok => { const s = net.createServer().listen(0, "127.0.0.1", () => { const p = s.address().port; s.close(() => ok(p)); }); });

/* WebView2 ignores WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS when the program runs as administrator, as on GitHub's machines. There, build.yml
   puts the same arguments in the machine's registry, with a fixed port, and says which one in KX_DEBUG_PORT. */
const FIXED = +process.env.KX_DEBUG_PORT || 0;
async function host(){
  const port = FIXED || await freePort(), proc = spawn(EXE, ["--window", VST3], { stdio:["pipe", "pipe", "inherit"], env:Object.assign({}, process.env, { KICK_EXPLORER_HOME:HOME }, FIXED ? {} : {
    /* the window is off screen: make the browser draw it anyway */
    WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS:`--remote-debugging-port=${port} --disable-features=CalculateNativeWinOcclusion --disable-backgrounding-occluded-windows --disable-renderer-backgrounding` }) });
  let buf = "", next = []; proc.stdout.on("data", d => { buf += d; let i; while((i = buf.indexOf("\n")) >= 0){ const l = buf.slice(0, i); buf = buf.slice(i + 1); const f = next.shift(); if(f) f(JSON.parse(l)); else console.log("  host: " + l); } });
  const ended = new Promise(ok => proc.on("exit", ok));
  const H = { ask:cmd => new Promise(ok => { next.push(ok); proc.stdin.write(cmd + "\n"); }), values:() => H.ask("values"), page:async name => { const T = await connect(await find(port, 90000), name, SHOTS); await T.loaded(); await until(() => T.js("return READY")); return T; },
    quit:async () => { proc.stdin.write("quit\n"); return Promise.race([ended, sleep(8000).then(() => { proc.kill(); return "it didn't close"; })]); } };
  return H;
}
/* when the window never shows its page, what there was: it's the only way to know on a computer nobody is looking at */
function diagnose(){
  const ps = c => { const r = spawnSync("powershell", ["-NoProfile", "-Command", c], { encoding:"utf8", timeout:30000 }); return (r.stdout || r.stderr || String(r.error || "")).trim(); };
  console.log("  running as administrator: " + ps("([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole('Administrators')"));
  console.log("  browsers of WebView2:\n" + (ps("Get-CimInstance Win32_Process -Filter \"Name='msedgewebview2.exe'\" | ? { $_.CommandLine -match 'kx Jos' -and $_.CommandLine -notmatch '--type=' } | % { $_.CommandLine }") || "none"));
  const data = path.join(HOME, "AppData"), list = d => { try{ return fs.readdirSync(d).join(", ") || "empty"; }catch(e){ return "doesn't exist"; } };
  console.log("  data folder: " + list(data) + " | WebView2: " + list(path.join(data, "WebView2")) + " | EBWebView: " + list(path.join(data, "WebView2", "EBWebView")).slice(0, 400));
  const log = path.join(data, "ui.log"); if(fs.existsSync(log)) console.log("  ui.log: " + fs.readFileSync(log, "utf8").slice(0, 1000));
}
const row = id => `.row[data-p="${id}"] .bar`, near = (a, b) => Math.abs(a - b) <= 1e-5 * Math.max(1, Math.abs(b));
/* what the plugin has and what the page shows must be the same */
async function agree(H, T, what){ let v, p, bad; await sleep(120); await until(async () => { v = await H.values(); p = await T.js("return V"); bad = Object.keys(p).filter(id => id !== "level" && !near(v[id], p[id])); return !bad.length; }); check(!bad.length, what, bad.map(id => `${id}: plugin ${v[id]}, page ${p[id]}`)); return v; }

(async () => {
  let H = await host(); if(SHOTS){ await sleep(400); await H.ask("close"); await H.ask("place 40 40"); await H.ask("open"); await sleep(300); }      /* for the photos the window goes on screen, behind everything */
  let T = await H.page("vst3"); const t0 = Date.now();
  check(await T.js("return IN_PLUGIN && READY && !modified()"), "the page loads inside the plugin, with the factory kick"); await agree(H, T, "the page and the plugin start out the same");
  if(SHOTS){ fs.mkdirSync(SHOTS, { recursive:true }); await sleep(300); check((await H.ask("photo " + path.join(SHOTS, "vst3_ventana.png"))).ok, "the photo of the window"); }
  /* a preset: it plays by itself, with the new kick */
  await H.ask("peak"); await T.click("#next"); let v = await agree(H, T, "changing preset reaches the plugin"); check(v.cut === 330 && v.dec === 400 && v.key === 6, "Rolling, without changing the key", [v.cut, v.dec, v.key]); let pk = 0; await until(async () => { pk = Math.max(pk, (await H.ask("peak")).peak); return pk > .25; }); check(pk > .25 && pk < .35, "and it plays, at the factory volume", pk);
  check(await until(() => T.js("return PL.hit > 0 && PL.hold > -12")), "the meter and the flash follow it", await T.js("return [PL.hit, PL.hold]"));
  await T.click('.piano button[aria-label="' + await T.js("return L.notes[7]") + '"]'); v = await agree(H, T, "the key reaches the plugin"); check(v.key === 8, "Sol", v.key);
  await T.drag(row("g_f"), 70); v = await agree(H, T, "dragging a knob reaches the plugin"); check(v.g_f !== 1007, "and moves it", v.g_f);
  /* the DAW moves something, plays and changes the tempo */
  await H.ask("set dec 250"); check(await until(() => T.js("return V.dec === 250 && ROW.dec.val.textContent === '250 ms'")), "automation shows up in the page", await T.js("return [V.dec, ROW.dec.val.textContent]"));
  const h0 = await T.js("return PL.hit"); await H.ask("note"); check(await until(() => T.js(`return PL.hit === ${h0 + 1}`)), "a note from the DAW moves the cursor"); await H.ask("transport 1 141.5"); check(await until(() => T.js("return BPM === 141.5")), "the song's tempo reaches the wave");
  await sleep(700); await H.ask("peak"); await T.click("#prev"); await sleep(200); check((await H.ask("peak")).peak === 0, "while the song plays, changing preset doesn't add an extra hit"); await H.ask("transport 0 141.5");
  /* a padlock, a preset of your own (a file) and the WAV with the strip's button */
  await T.click('.row[data-p="dec"] .lk'); await T.js(`put("hold", 44)`); await T.js(`savePreset("Mi kick nº 1"); menu(false);`); const f = path.join(PRESETS, "Mi kick nº 1.json"); await until(async () => fs.existsSync(f) && await T.js("return USER.length === 1")); check(fs.existsSync(f) && JSON.parse(fs.readFileSync(f, "utf8")).params.hold === 44 && await T.js("return USER.length === 1 && USER[0].file === 'Mi kick nº 1.json' && !modified()"), "saving a preset makes a file", fs.existsSync(PRESETS) ? fs.readdirSync(PRESETS) : "no folder");
  const size = await H.ask("size"); check(size.w === 1150 && size.h === 640, "the window opens at 1150×640", size); await H.ask(`click 300 ${size.h - 22}`); let wavs = []; await until(() => { wavs = fs.readdirSync(DOCS).filter(n => n.endsWith(".wav")); return wavs.length; });
  check(wavs.length === 1 && /^Mi kick nº 1 \(Gm\) [0-9a-f]{8}\.wav$/.test(wavs[0]) && fs.statSync(path.join(DOCS, wavs[0])).size > 20000, "the strip's button saves the WAV", wavs); check(await until(async () => (await T.js("return $('help').textContent")).endsWith(wavs[0] || "?")), "and the page says so", await T.js("return $('help').textContent"));
  if(SHOTS) await H.ask("photo " + path.join(SHOTS, "vst3_ventana2.png"));
  /* closing and opening the window, and then the whole project in another instance */
  await T.js("abGo(1); put('hold', 99);"); await sleep(400); const look = "return JSON.stringify([V, Object.keys(LOCK), CUR, PRE.name, SLOT[1 - CUR].state.v.hold, modified()])", s1 = await T.js(look); T.end(); await H.ask("size 1300 723"); await H.ask("close"); await sleep(200); await H.ask("open"); T = await H.page("vst3 reopened");
  check(await T.js(look) === s1, "closing and opening the window loses nothing", [s1.slice(-90), (await T.js(look)).slice(-90)]); const s2 = await H.ask("size"); check(s2.w === 1300 && s2.h === 723, "not even the size", s2); await agree(H, T, "and it still agrees with the plugin");
  const proj = path.join(HOME, "proyecto.bin"); check((await H.ask("save " + proj)).ok, "saving the project"); await T.js("setLang('pt')"); await sleep(200); check(!T.errors.length, "no JavaScript errors", T.errors); T.end(); check(await H.quit() === 0, "the host closes cleanly");
  H = await host(); T = await H.page("vst3 again"); check(await T.js("return LANG") === "pt", "the language stays chosen"); await H.ask("load " + proj); check(await until(async () => await T.js(look) === s1), "loading the project with the window open updates it", [s1.slice(-90), (await T.js(look)).slice(-90)]); await agree(H, T, "same as the plugin");
  await T.click("#pname"); await sleep(100); await T.click("#menu .del"); check(await until(() => !fs.existsSync(f)), "deleting a preset removes the file"); check(!T.errors.length, "no JavaScript errors", T.errors); T.end(); check(await H.quit() === 0, "and it closes cleanly");
  const log = path.join(HOME, "AppData", "ui.log"); check(!fs.existsSync(log), "ui.log is empty", fs.existsSync(log) ? fs.readFileSync(log, "utf8").slice(0, 500) : ""); console.log(`  ${((Date.now() - t0) / 1000).toFixed(1)} s`);
})().catch(e => { check(false, "the test broke off", String(e && e.stack || e).slice(0, 800)); diagnose(); }).finally(async () => {
  await sleep(500); try{ fs.rmSync(HOME, { recursive:true, force:true, maxRetries:10, retryDelay:300 }); }catch(e){}
  console.log(`${score.count} checks, ${score.fails} failures`); process.exit(score.fails ? 1 : 0);
});
