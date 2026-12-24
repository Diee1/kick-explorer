/* The page's synthesizer (KX_SYNTH, in ui/kick-explorer.html) must sound the same as the plugin's (engine/KXSynth.cpp).
   Compares the version, the knobs table, the factory kick and random recipes at 44.1 and 48 kHz.
   Usage: node tests/check_js.js path/to/kx_test.exe [count=60]
   Passes if the lengths match and the worst difference is below 1e-9. */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), { spawnSync } = require("child_process");

const html = fs.readFileSync(path.join(__dirname, "../ui/kick-explorer.html"), "utf8");
const a = html.indexOf("function KX_SYNTH(){"), b = html.indexOf("</script>", a);
const K = new Function(html.slice(a, b) + "\nreturn KX_SYNTH();")();
const exe = process.argv[2], count = +(process.argv[3] || 60);
if(!exe){ console.error("usage: node tests/check_js.js kx_test.exe [count]"); process.exit(2); }
let fails = 0;
function fail(t){ fails++; console.log("FAIL: " + t); }
function run(args){ const r = spawnSync(exe, args, { encoding:"utf8" }); if(r.status !== 0) throw new Error("kx_test " + args.join(" ") + ": " + r.stderr); return r.stdout.trim().split(/\r?\n/); }

/* the version shown when hovering over the name: it is what a bug report asks for */
const version = /project\(KickExplorer VERSION (\S+)/.exec(fs.readFileSync(path.join(__dirname, "../CMakeLists.txt"), "utf8"))[1];
if(!html.includes(`data-n="Kick Explorer ${version}"`)) fail(`the page doesn't say it is version ${version}, the one in CMakeLists.txt`);

/* the table and the factory kick */
const table = run(["--table"]).map(l => l.trim().split(/\s+/)), ids = table.map(t => t[0]);
if(ids.join() !== K.PARAMS.map(d => d[0]).join()) fail("the IDs don't match");
else table.forEach((t, i) => K.PARAMS[i].slice(1).forEach((v, k) => { if(v !== +t[k + 1]) fail(`different table at ${t[0]}: C++ ${t.slice(1)}, JS ${K.PARAMS[i].slice(1)}`); }));
run(["--factory"]).forEach(l => { const [id, v] = l.trim().split(/\s+/); if(+v !== K.FACTORY[id]) fail(`different factory value at ${id}: C++ ${v}, JS ${K.FACTORY[id]}`); });

/* recipes: neutral, factory, factory in every key, and random ones on each knob's step */
let seed = 7;
function rnd(){ seed = (seed + 0x6D2B79F5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed); t ^= t + Math.imul(t ^ (t >>> 7), 61 | t); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; }
function at(d, u){ const [, mn, mx, st, , lg] = d, v = lg ? mn * Math.pow(mx / mn, u) : mn + u * (mx - mn), inv = Math.round(1 / st); return Math.min(mx, Math.max(mn, st < 1 ? Math.round(v * inv) / inv : Math.round(v / st) * st)); }
const recipes = [K.defaults(), K.factory()];
for(let key = 0; key <= 12; key++) recipes.push(Object.assign(K.factory(), { key, koct:key % 3 - 1, ktgt:key % 2, kmode:key % 4 < 2 ? 0 : 1, rtune:key % 2, cl_lev:key % 3 ? -60 : -6 }));
for(let i = 0; i < count; i++){
  const p = {}; K.PARAMS.forEach(d => { p[d[0]] = at(d, rnd()); });
  p.hold = Math.round(rnd() * 300); p.dec = Math.round(20 + rnd() * 700); p.rtime = Math.round(50 + rnd() * 600); p.cl_dec = Math.round(20 + rnd() * 500); p.cl_hold = Math.round(rnd() * 200);
  ids.filter(id => /_on$/.test(id)).forEach(id => { p[id] = rnd() < .85 ? 1 : 0; });
  if(i % 2) p.g_lev = Math.round(rnd() * 300 - 150) / 10; if(i % 3) p.cl_lev = Math.round(rnd() * 200 - 150) / 10; if(i % 3 === 0) p.room = 0; if(i % 4) p.mon = 0; if(i % 5 === 0) p.cut = 0;
  recipes.push(p);
}

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "kx-"));
let worst = 0, same = 0, total = 0;
for(const sr of [44100, 48000]){
  const rf = path.join(tmp, "r.txt"), of = path.join(tmp, "o" + sr + ".bin");
  fs.writeFileSync(rf, recipes.map(p => ids.map(id => String(p[id])).join(" ")).join("\n") + "\n");
  run(["--batch", rf, of, String(sr)]);
  const buf = fs.readFileSync(of); let off = 0;
  const take = n => { const x = new Float64Array(buf.buffer.slice(buf.byteOffset + off, buf.byteOffset + off + n * 8)); off += n * 8; return x; };
  recipes.forEach((p, i) => {
    const n = buf.readInt32LE(off), st = buf.readInt32LE(off + 4); off += 8;
    const L = take(n), R = take(n), o = K.render(p, sr);
    if(o.L.length !== n || o.stereo !== !!st) return fail(`recipe ${i} at ${sr}: length ${n} and ${o.L.length}, stereo ${!!st} and ${o.stereo}`);
    let d = 0;
    for(let j = 0; j < n; j++){
      d = Math.max(d, Math.abs(L[j] - o.L[j]), Math.abs(R[j] - o.R[j]));
      same += (Math.fround(L[j]) === Math.fround(o.L[j])) + (Math.fround(R[j]) === Math.fround(o.R[j])); total += 2;
    }
    worst = Math.max(worst, d); if(!(d < 1e-9)) fail(`recipe ${i} at ${sr}: difference ${d.toExponential(2)}  ${JSON.stringify(p)}`);
  });
}
console.log(`${recipes.length} recipes at 44.1 and 48 kHz: worst difference ${worst.toExponential(2)}; equal in float32 ${(100 * same / total).toFixed(4)}% of ${total} samples; ${fails} failures`);
process.exit(fails ? 1 : 0);
