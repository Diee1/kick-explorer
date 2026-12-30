/* Makes the web version of the interface, for GitHub Pages: the same page, but a phone shows it whole instead of a corner of it.
   Usage: node tools/site.js [folder]   (out/site if you don't say) */
"use strict";
const fs = require("fs"), path = require("path"), OUT = path.resolve(process.argv[2] || path.join(__dirname, "../out/site"));
const html = fs.readFileSync(path.join(__dirname, "../ui/kick-explorer.html"), "utf8"), PHONE = 'content="width=device-width,initial-scale=1"';
if(html.split(PHONE).length !== 2){ console.error("the page's viewport isn't what this expects: " + PHONE); process.exit(1); }
fs.mkdirSync(OUT, { recursive:true }); fs.writeFileSync(path.join(OUT, "index.html"), html.replace(PHONE, 'content="width=1300"')); console.log(path.join(OUT, "index.html"));
