/* The factory kick as the page exports it: node tests/wav_ref.js out.wav rate (plugin_test.cpp compares it) */
"use strict";
const fs = require("fs"), path = require("path"), html = fs.readFileSync(path.join(__dirname, "../ui/kick-explorer.html"), "utf8");
function cut(from, to){ const a = html.indexOf(from); if(a < 0) throw new Error("can't find " + from); return html.slice(a, html.indexOf(to, a)); }
const K = new Function(cut("function KX_SYNTH(){", "</script>") + "\nreturn KX_SYNTH();")(), wav24 = new Function(cut("function wav24(o, sr){", "\nfunction saveWav(){") + "\nreturn wav24;")(), sr = +process.argv[3];
fs.writeFileSync(process.argv[2], Buffer.from(wav24(K.render(K.factory(), sr), sr)));
