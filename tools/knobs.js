/* Writes docs/knobs.md and docs/knobs.es.md: every knob with its ID in the recipes, its range and what you hear.
     node tools/knobs.js            writes them
     node tools/knobs.js --check    only checks that they are up to date (used by ctest)
   It also checks that the knobs named in the guides (docs/guide*.md, "**Block › Knob**") exist.
   The names and the descriptions are the ones in the interface (ui/kick-explorer.html): edit them there, not in docs/. */
"use strict";
const fs = require("fs"), path = require("path");
const html = fs.readFileSync(path.join(__dirname, "../ui/kick-explorer.html"), "utf8");
const cut = (a, b) => { const i = html.indexOf(a), j = html.indexOf(b, i); if(i < 0 || j < 0) throw new Error("can't find " + (i < 0 ? a : b) + " in the page"); return html.slice(i, j); };
const { TXT, BLOCKS, UNIT, P, FACTORY, K } = new Function(cut("function KX_SYNTH(){", "</script>") + cut("var TXT = {", "var BLOCK_OF") + "\nreturn { TXT, BLOCKS, UNIT, P, FACTORY, K };")();

const DOC = {
  en:{ file:"knobs.md", to:" to ", on:"switch", cols:["ID", "Knob", "Range", "Neutral", FACTORY[0].name, "What you hear"], other:"Key and output", intro:`# Every knob

This list is what recipes are written with. A recipe is text: **Copy** puts it on the clipboard and **Paste** applies it.

\`\`\`json
{ "kickexplorer": 1, "name": "My kick", "params": { "dec": 400, "cut": 330, "g_lev": 4 } }
\`\`\`

- Whatever a recipe doesn't mention goes to its **Neutral** value. To change one thing, start from a full recipe.
- Values outside the range are moved to the nearest end.
- Switches: 1 is on, 0 is off.
- Presets never change the key. A recipe you paste does, if it brings one.
- What is locked with a padlock doesn't move.

How the sound is made, step by step: [\`engine/KXSynth.cpp\`](../engine/KXSynth.cpp). Which one to move for what you want to hear: [the guide](guide.md).
` },
  es:{ file:"knobs.es.md", to:" a ", on:"interruptor", cols:["ID", "Perilla", "Rango", "Neutro", FACTORY[0].name, "Qué se escucha"], other:"Key y salida", intro:`# Todas las perillas

Con esta lista se escriben las recetas. Una receta es texto: **Copiar** la deja en el portapapeles y **Pegar** la aplica.

\`\`\`json
{ "kickexplorer": 1, "name": "Mi kick", "params": { "dec": 400, "cut": 330, "g_lev": 4 } }
\`\`\`

- Lo que la receta no nombra va a su valor **Neutro**. Para cambiar una sola cosa, partí de una receta completa.
- Un valor fuera del rango se lleva al extremo más cercano.
- Interruptores: 1 es prendido y 0, apagado.
- Los presets nunca cambian la key. Una receta pegada sí, si la trae.
- Lo que tiene candado no se mueve.
- Los números van con punto, como en el ejemplo.

Cómo se arma el sonido, paso a paso: [\`engine/KXSynth.cpp\`](../engine/KXSynth.cpp). Cuál mover según lo que querés escuchar: [la guía](guide.es.md).
` }
};
const KEYS = ["key", "kmode", "ktgt", "koct", "mon"], WHOLE = K.factory();
const num = v => String(+v.toFixed(4));                                 /* with a plain "-", as it goes in a recipe */

function build(lang){
  const L = TXT[lang], D = DOC[lang], seen = new Set();
  const options = id => id === "key" ? [L.ui.free].concat(L.notes) : id === "koct" || id === "g_n" ? null : L.o[id];
  function row(id){
    const p = P[id], o = options(id); seen.add(id);
    const range = o ? o.map((t, i) => `${p.min + i} ${t}`).join(", ") : num(p.min) + D.to + num(p.max) + (UNIT[id] ? " " + UNIT[id] : "");
    return `| \`${id}\` | ${L.p[id][0]} | ${range} | ${num(p.neutral)} | ${num(WHOLE[id])} | ${L.p[id][1]} |`;
  }
  const head = `| ${D.cols.join(" | ")} |\n|${D.cols.map(() => "---").join("|")}|`;
  const out = [D.intro];
  for(const b of Object.keys(BLOCKS)){ const B = BLOCKS[b]; if(B.sw) seen.add(B.sw); out.push(`## ${L.b[b]}${B.sw ? ` (${D.on}: \`${B.sw}\`)` : ""}\n\n${head}\n${B.rows.map(row).join("\n")}\n`); }
  out.push(`## ${D.other}\n\n${head}\n${KEYS.map(row).join("\n")}\n`);
  const missing = K.PARAMS.map(d => d[0]).filter(id => !seen.has(id)); if(missing.length) throw new Error("knobs without a place in the list: " + missing);
  return out.join("\n");
}

let old = 0;
for(const lang of Object.keys(DOC)){
  const f = path.join(__dirname, "../docs", DOC[lang].file), text = build(lang), now = fs.existsSync(f) ? fs.readFileSync(f, "utf8").replace(/\r\n/g, "\n") : "";
  if(text === now) continue;
  if(process.argv.includes("--check")){ console.log(`docs/${DOC[lang].file} is out of date: run node tools/knobs.js`); old++; }
  else { fs.mkdirSync(path.dirname(f), { recursive:true }); fs.writeFileSync(f, text); console.log("docs/" + DOC[lang].file); }
}
/* the guides: in the "What to move" column, each bold text is a "Block › Knob", or another knob of the block just named */
for(const [lang, file] of [["en", "guide.md"], ["es", "guide.es.md"]]){
  const L = TXT[lang], names = {}; for(const b of Object.keys(BLOCKS)) names[L.b[b]] = BLOCKS[b].rows.map(id => L.p[id][0]); names[L.p.key[0]] = KEYS.map(id => L.p[id][0]);
  let block = ""; const rows = fs.readFileSync(path.join(__dirname, "../docs", file), "utf8").split("\n").filter(l => l.startsWith("| "));
  for(const m of rows.map(l => l.split("|")[2]).join("\n").matchAll(/\*\*([^*]+)\*\*/g)){
    const p = m[1].split(" › "), knob = p.pop(); block = p[0] || block;
    if(!(names[block] || []).includes(knob)){ console.log(`docs/${file} names a knob that doesn't exist: ${block} › ${knob}`); old++; }
  }
}
if(old) process.exit(1);
console.log("The list of knobs is up to date");
