/* Pasa los presets de la carpeta presets/ a la página (ui/kick-explorer.html), que es un solo archivo.
     node tools/presets.js            valida los presets y los escribe en la página
     node tools/presets.js --check    solo comprueba que estén bien y que la página esté al día (lo usa ctest)
   Un preset es una receta copiada de Kick Explorer (botón Copiar) con autor y estilo:
     { "kickexplorer": 1, "name": "...", "author": "...", "style": "Techno", "params": { ... } }
   Van en orden alfabético de archivo (por eso empiezan con un número). La key no se guarda: los presets no la cambian. */
"use strict";
const fs = require("fs"), path = require("path");
const DIR = path.join(__dirname, "../presets"), PAGE = path.join(__dirname, "../ui/kick-explorer.html"), OPEN = "/*<presets>*/", CLOSE = "/*</presets>*/";
const SKIP = ["key", "kmode", "koct", "ktgt", "mon"];
const html = fs.readFileSync(PAGE, "utf8"), a = html.indexOf("function KX_SYNTH(){"), K = new Function(html.slice(a, html.indexOf("</script>", a)) + "\nreturn KX_SYNTH();")();
const SPEC = {}; K.PARAMS.forEach(d => { SPEC[d[0]] = d; });
const errors = [], names = new Set(), list = [];

for(const file of fs.readdirSync(DIR).filter(f => f.endsWith(".json")).sort()){
  const bad = t => errors.push(`presets/${file}: ${t}`); let o;
  try{ o = JSON.parse(fs.readFileSync(path.join(DIR, file), "utf8")); }catch(e){ bad("no es un JSON válido (" + e.message + ")"); continue; }
  if(o.kickexplorer !== 1 || !o.params) bad("no es una receta de Kick Explorer");
  if(typeof o.name !== "string" || !o.name.trim() || o.name.length > 40) bad("le falta el nombre (hasta 40 letras)");
  if(names.has(o.name)) bad("ya hay otro preset con ese nombre"); names.add(o.name);
  const params = {};
  for(const [id, v] of Object.entries(o.params || {})){
    const d = SPEC[id]; if(!d){ bad("no existe la perilla " + id); continue; } if(SKIP.includes(id)) continue;
    const [, mn, mx, st] = d, inv = Math.round(1 / st), s = st < 1 ? Math.round(v * inv) / inv : Math.round(v / st) * st;
    if(typeof v !== "number" || !(v >= mn && v <= mx)) bad(`${id} = ${v} está fuera de rango (${mn} a ${mx})`); else if(Math.abs(s - v) > 1e-9) bad(`${id} = ${v} no cae en el paso de la perilla (${st})`);
    params[id] = v;
  }
  for(const d of K.PARAMS) if(!SKIP.includes(d[0]) && params[d[0]] == null) params[d[0]] = d[4];      /* lo que falta, neutro */
  list.push({ name:o.name, author:o.author || "", style:o.style || "", params });
}
/* el primero es el kick de fábrica: tiene que ser el mismo que el del motor */
if(!list.length) errors.push("no hay presets"); else for(const id in list[0].params) if(list[0].params[id] !== K.FABRICA[id]) errors.push(`${list[0].name}: ${id} = ${list[0].params[id]} y en FABRICA vale ${K.FABRICA[id]}`);

const i = html.indexOf(OPEN), j = html.indexOf(CLOSE), text = "[\n" + list.map(p => "  " + JSON.stringify(p)).join(",\n") + "\n]";
if(i < 0 || j < i) errors.push("no encontré las marcas de los presets en la página");
if(errors.length){ console.log(errors.join("\n")); process.exit(1); }
const out = html.slice(0, i + OPEN.length) + text + html.slice(j);
if(process.argv.includes("--check")){ if(out !== html){ console.log("La página no tiene los últimos presets: corré node tools/presets.js"); process.exit(1); } console.log(`${list.length} presets bien, y la página al día`); }
else { if(out !== html) fs.writeFileSync(PAGE, out); console.log(`${list.length} presets en la página: ${list.map(p => p.name).join(", ")}`); }
