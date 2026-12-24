/* Copies the presets in the presets/ folder into the page (ui/kick-explorer.html), which is a single file.
     node tools/presets.js            validates the presets and writes them into the page
     node tools/presets.js --check    only checks that they are fine and that the page is up to date (used by ctest)
   A preset is a recipe copied from Kick Explorer (the Copy button) plus an author and a style:
     { "kickexplorer": 1, "name": "...", "author": "...", "style": "Techno", "params": { ... } }
   They go in alphabetical order of file name (that is why they start with a number). The key isn't saved: presets don't change it. */
"use strict";
const fs = require("fs"), path = require("path");
const DIR = path.join(__dirname, "../presets"), PAGE = path.join(__dirname, "../ui/kick-explorer.html"), OPEN = "/*<presets>*/", CLOSE = "/*</presets>*/";
const SKIP = ["key", "kmode", "koct", "ktgt", "mon"];
const html = fs.readFileSync(PAGE, "utf8"), a = html.indexOf("function KX_SYNTH(){"), K = new Function(html.slice(a, html.indexOf("</script>", a)) + "\nreturn KX_SYNTH();")();
const SPEC = {}; K.PARAMS.forEach(d => { SPEC[d[0]] = d; });
const errors = [], names = new Set(), list = [];

for(const file of fs.readdirSync(DIR).filter(f => f.endsWith(".json")).sort()){
  const bad = t => errors.push(`presets/${file}: ${t}`); let o;
  try{ o = JSON.parse(fs.readFileSync(path.join(DIR, file), "utf8")); }catch(e){ bad("not valid JSON (" + e.message + ")"); continue; }
  if(o.kickexplorer !== 1 || !o.params) bad("not a Kick Explorer recipe");
  if(typeof o.name !== "string" || !o.name.trim() || o.name.length > 40) bad("it needs a name (up to 40 characters)");
  if(names.has(o.name)) bad("another preset already has that name"); names.add(o.name);
  const params = {};
  for(const [id, v] of Object.entries(o.params || {})){
    const d = SPEC[id]; if(!d){ bad("there is no knob called " + id); continue; } if(SKIP.includes(id)) continue;
    const [, mn, mx, st] = d, inv = Math.round(1 / st), s = st < 1 ? Math.round(v * inv) / inv : Math.round(v / st) * st;
    if(typeof v !== "number" || !(v >= mn && v <= mx)) bad(`${id} = ${v} is out of range (${mn} to ${mx})`); else if(Math.abs(s - v) > 1e-9) bad(`${id} = ${v} doesn't fall on the knob's step (${st})`);
    params[id] = v;
  }
  for(const d of K.PARAMS) if(!SKIP.includes(d[0]) && params[d[0]] == null) params[d[0]] = d[4];      /* whatever is missing, neutral */
  list.push({ name:o.name, author:o.author || "", style:o.style || "", params });
}
/* the first one is the factory kick: it must be the same as the engine's */
if(!list.length) errors.push("there are no presets"); else for(const id in list[0].params) if(list[0].params[id] !== K.FACTORY[id]) errors.push(`${list[0].name}: ${id} = ${list[0].params[id]} and in FACTORY it is ${K.FACTORY[id]}`);

const i = html.indexOf(OPEN), j = html.indexOf(CLOSE), text = "[\n" + list.map(p => "  " + JSON.stringify(p)).join(",\n") + "\n]";
if(i < 0 || j < i) errors.push("can't find the preset marks in the page");
if(errors.length){ console.log(errors.join("\n")); process.exit(1); }
const out = html.slice(0, i + OPEN.length) + text + html.slice(j);
if(process.argv.includes("--check")){ if(out !== html){ console.log("The page doesn't have the latest presets: run node tools/presets.js"); process.exit(1); } console.log(`${list.length} presets are fine, and the page is up to date`); }
else { if(out !== html) fs.writeFileSync(PAGE, out); console.log(`${list.length} presets in the page: ${list.map(p => p.name).join(", ")}`); }
