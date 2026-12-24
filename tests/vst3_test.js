/* El plugin terminado con su ventana de verdad: kx_plugintest carga el .vst3 como lo carga un DAW, con el audio corriendo, y esta
   prueba maneja la página de adentro con clics y mira qué llega al otro lado.
   Uso: node tests/vst3_test.js ruta/a/kx_plugintest.exe "ruta/a/Kick Explorer.vst3" [--shots carpeta]
   Todo lo que se guarda (presets, WAV, ajustes) va a una carpeta temporal: no toca lo que tengas en Documentos. */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), net = require("net"), { spawn } = require("child_process"), { sleep, find, connect, check, score } = require("./cdp.js");
const args = process.argv.slice(2), si = args.indexOf("--shots"), SHOTS = si >= 0 ? path.resolve(args.splice(si, 2)[1]) : null, [EXE, VST3] = args;
if(!EXE || !VST3){ console.error('uso: node tests/vst3_test.js kx_plugintest.exe "Kick Explorer.vst3"'); process.exit(2); }
const HOME = fs.mkdtempSync(path.join(os.tmpdir(), "kxvst-")), PRESETS = path.join(HOME, "Documents", "Presets"), DOCS = path.join(HOME, "Documents");
const freePort = () => new Promise(ok => { const s = net.createServer().listen(0, "127.0.0.1", () => { const p = s.address().port; s.close(() => ok(p)); }); });

async function host(){
  const port = await freePort(), proc = spawn(EXE, ["--window", VST3], { stdio:["pipe", "pipe", "inherit"], env:Object.assign({}, process.env, { KICK_EXPLORER_HOME:HOME,
    /* la ventana está fuera de la pantalla: que el navegador la dibuje igual */
    WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS:`--remote-debugging-port=${port} --disable-features=CalculateNativeWinOcclusion --disable-backgrounding-occluded-windows --disable-renderer-backgrounding` }) });
  let buf = "", next = []; proc.stdout.on("data", d => { buf += d; let i; while((i = buf.indexOf("\n")) >= 0){ const l = buf.slice(0, i); buf = buf.slice(i + 1); const f = next.shift(); if(f) f(JSON.parse(l)); else console.log("  host: " + l); } });
  const ended = new Promise(ok => proc.on("exit", ok));
  const H = { ask:cmd => new Promise(ok => { next.push(ok); proc.stdin.write(cmd + "\n"); }), values:() => H.ask("values"), page:async name => { const T = await connect(await find(port), name, SHOTS); await T.loaded(); for(let i = 0; i < 100 && !await T.js("return READY"); i++) await sleep(30); return T; },
    quit:async () => { proc.stdin.write("quit\n"); return Promise.race([ended, sleep(8000).then(() => { proc.kill(); return "no cerró"; })]); } };
  return H;
}
const row = id => `.row[data-p="${id}"] .bar`, near = (a, b) => Math.abs(a - b) <= 1e-5 * Math.max(1, Math.abs(b));
/* lo que tiene el plugin y lo que muestra la página tienen que ser lo mismo */
async function agree(H, T, what){ await sleep(120); const v = await H.values(), p = await T.js("return V"), bad = Object.keys(p).filter(id => id !== "level" && !near(v[id], p[id])); check(!bad.length, what, bad.map(id => `${id}: plugin ${v[id]}, página ${p[id]}`)); return v; }

(async () => {
  let H = await host(); if(SHOTS){ await sleep(400); await H.ask("close"); await H.ask("place 40 40"); await H.ask("open"); await sleep(300); }      /* para las fotos la ventana va en la pantalla, atrás de todo */
  let T = await H.page("vst3"); const t0 = Date.now();
  check(await T.js("return IN_PLUGIN && READY && !modified()"), "la página carga adentro del plugin, con el kick de fábrica"); await agree(H, T, "la página y el plugin arrancan iguales");
  if(SHOTS){ fs.mkdirSync(SHOTS, { recursive:true }); await sleep(300); check((await H.ask("photo " + path.join(SHOTS, "vst3_ventana.png"))).ok, "la foto de la ventana"); }
  /* un preset: suena solo, con el kick nuevo */
  await H.ask("peak"); await T.click("#next"); let v = await agree(H, T, "cambiar de preset llega al plugin"); check(v.cut === 330 && v.dec === 400 && v.key === 6, "Rolling, sin cambiar la key", [v.cut, v.dec, v.key]); await sleep(150); const pk = (await H.ask("peak")).peak; check(pk > .25 && pk < .35, "y suena, con el volumen de fábrica", pk);
  check(await T.js("return PL.hit > 0 && PL.hold > -12"), "el medidor y el destello lo siguen", await T.js("return [PL.hit, PL.hold]"));
  await T.click('.piano button[aria-label="' + await T.js("return L.notes[7]") + '"]'); v = await agree(H, T, "la key llega al plugin"); check(v.key === 8, "Sol", v.key);
  await T.drag(row("g_f"), 70); v = await agree(H, T, "arrastrar una perilla llega al plugin"); check(v.g_f !== 1007, "y la mueve", v.g_f);
  /* el DAW mueve algo, toca y cambia el tempo */
  await H.ask("set dec 250"); await sleep(150); check(await T.js("return V.dec === 250 && ROW.dec.val.textContent === '250 ms'"), "la automatización se ve en la página", await T.js("return [V.dec, ROW.dec.val.textContent]"));
  const h0 = await T.js("return PL.hit"); await H.ask("note"); await sleep(150); check(await T.js("return PL.hit") === h0 + 1, "una nota del DAW mueve el cursor"); await H.ask("transport 1 141.5"); await sleep(150); check(await T.js("return BPM") === 141.5, "el tempo del tema llega a la onda");
  await sleep(700); await H.ask("peak"); await T.click("#prev"); await sleep(200); check((await H.ask("peak")).peak === 0, "con el tema sonando, cambiar de preset no mete un golpe de más"); await H.ask("transport 0 141.5");
  /* candado, preset propio (un archivo) y WAV con el botón de la franja */
  await T.click('.row[data-p="dec"] .lk'); await T.js(`put("hold", 44)`); await T.js(`savePreset("Mi kick nº 1"); menu(false);`); await sleep(300); const f = path.join(PRESETS, "Mi kick nº 1.json"); check(fs.existsSync(f) && JSON.parse(fs.readFileSync(f, "utf8")).params.hold === 44 && await T.js("return USER.length === 1 && USER[0].file === 'Mi kick nº 1.json' && !modified()"), "guardar un preset hace un archivo", fs.existsSync(PRESETS) ? fs.readdirSync(PRESETS) : "sin carpeta");
  const size = await H.ask("size"); check(size.w === 1150 && size.h === 640, "la ventana arranca en 1150×640", size); await H.ask(`click 300 ${size.h - 22}`); let wavs = []; for(let i = 0; i < 40 && !wavs.length; i++){ await sleep(50); wavs = fs.readdirSync(DOCS).filter(n => n.endsWith(".wav")); }
  check(wavs.length === 1 && /^Mi kick nº 1 \(Gm\) [0-9a-f]{8}\.wav$/.test(wavs[0]) && fs.statSync(path.join(DOCS, wavs[0])).size > 20000, "el botón de la franja guarda el WAV", wavs); check((await T.js("return $('help').textContent")).endsWith(wavs[0] || "?"), "y la página avisa", await T.js("return $('help').textContent"));
  if(SHOTS) await H.ask("photo " + path.join(SHOTS, "vst3_ventana2.png"));
  /* cerrar y abrir la ventana, y después el proyecto entero en otra instancia */
  await T.js("abGo(1); put('hold', 99);"); await sleep(150); const look = "return JSON.stringify([V, Object.keys(LOCK), CUR, PRE.name, SLOT[1 - CUR].state.v.hold, modified()])", s1 = await T.js(look); T.end(); await H.ask("size 1300 723"); await H.ask("close"); await sleep(200); await H.ask("open"); T = await H.page("vst3 reabierto");
  check(await T.js(look) === s1, "cerrar y abrir la ventana no pierde nada", [s1.slice(-90), (await T.js(look)).slice(-90)]); const s2 = await H.ask("size"); check(s2.w === 1300 && s2.h === 723, "ni el tamaño", s2); await agree(H, T, "y sigue de acuerdo con el plugin");
  const proj = path.join(HOME, "proyecto.bin"); check((await H.ask("save " + proj)).ok, "guardar el proyecto"); await T.js("setLang('pt')"); await sleep(200); check(!T.errors.length, "sin errores de JavaScript", T.errors); T.end(); check(await H.quit() === 0, "el host cierra sin problemas");
  H = await host(); T = await H.page("vst3 otra vez"); check(await T.js("return LANG") === "pt", "el idioma queda elegido"); await H.ask("load " + proj); await sleep(300); check(await T.js(look) === s1, "abrir el proyecto con la ventana abierta la pone al día", [s1.slice(-90), (await T.js(look)).slice(-90)]); await agree(H, T, "igual que el plugin");
  await T.click("#pname"); await sleep(100); await T.click("#menu .del"); await sleep(400); check(!fs.existsSync(f), "borrar un preset saca el archivo"); check(!T.errors.length, "sin errores de JavaScript", T.errors); T.end(); check(await H.quit() === 0, "y cierra bien");
  const log = path.join(HOME, "AppData", "ui.log"); check(!fs.existsSync(log), "ui.log vacío", fs.existsSync(log) ? fs.readFileSync(log, "utf8").slice(0, 500) : ""); console.log(`  ${((Date.now() - t0) / 1000).toFixed(1)} s`);
})().catch(e => check(false, "la prueba se cortó", String(e && e.stack || e).slice(0, 800))).finally(async () => {
  await sleep(500); try{ fs.rmSync(HOME, { recursive:true, force:true, maxRetries:10, retryDelay:300 }); }catch(e){}
  console.log(`${score.count} comprobaciones, ${score.fails} fallas`); process.exit(score.fails ? 1 : 0);
});
