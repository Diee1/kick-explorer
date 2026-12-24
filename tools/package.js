/* Builds the zip people download: the VST3, the Standalone, how to install them and every license.
     node tools/package.js [build folder=build]     writes out/Kick-Explorer-<version>-Windows.zip
   Build in Release first. The third-party licenses are copied from the JUCE and WebView2 folders that build used. */
"use strict";
const fs = require("fs"), path = require("path"), os = require("os"), { execFileSync } = require("child_process");
const ROOT = path.join(__dirname, ".."), BUILD = path.resolve(process.argv[2] || path.join(ROOT, "build")), OUT = path.join(ROOT, "out");
const read = f => { if(!fs.existsSync(f)){ console.error("Missing: " + f); process.exit(1); } return fs.readFileSync(f, "utf8").replace(/^\uFEFF/, "").replace(/\r\n/g, "\n"); };
const version = /project\(KickExplorer VERSION (\S+)/.exec(read(path.join(ROOT, "CMakeLists.txt")))[1];
const cache = read(path.join(BUILD, "CMakeCache.txt")), fromCache = k => { const m = new RegExp("^" + k + ":[A-Z]+=(.*)$", "m").exec(cache); return m && m[1]; };
const JUCE = fromCache("JUCE_SOURCE_DIR"), NUGET = [path.join(BUILD, "_deps/nuget"), fromCache("JUCE_WEBVIEW2_PACKAGE_LOCATION")].find(d => d && fs.existsSync(d));
const WEBVIEW = NUGET && fs.readdirSync(NUGET).filter(d => d.startsWith("Microsoft.Web.WebView2")).map(d => path.join(NUGET, d)).sort().pop();
if(!JUCE || !WEBVIEW){ console.error("Can't find JUCE or the WebView2 SDK from " + BUILD); process.exit(1); }

/* what ends up inside the plugin, and where each license is */
const M = path.join(JUCE, "modules"), VST = path.join(M, "juce_audio_processors_headless/format_types/VST3_SDK"), GFX = path.join(M, "juce_graphics");
const PARTS = [
  ["JUCE", "the plugin framework, used under the AGPL-3.0 (https://juce.com)", path.join(JUCE, "LICENSE.md")],
  ["VST3 SDK", "MIT license, Steinberg Media Technologies GmbH", path.join(VST, "LICENSE.txt")],
  ["Microsoft Edge WebView2 SDK", "shows the interface", path.join(WEBVIEW, "LICENSE.txt")],
  ["zlib", "", path.join(M, "juce_core/zip/zlib/LICENSE")],
  ["HarfBuzz", "", path.join(GFX, "fonts/harfbuzz/COPYING")],
  ["SheenBidi", "", path.join(GFX, "unicode/sheenbidi/LICENSE")],
  ["LunaSVG", "", path.join(GFX, "drawables/lunasvg/LICENSE")],
  ["PlutoVG", "", path.join(GFX, "drawables/lunasvg/plutovg/LICENSE")],
  ["libpng", "", path.join(GFX, "image_formats/pnglib/LICENSE")],
  ["libwebp", "", path.join(GFX, "image_formats/libwebp/COPYING")],
  ["libjpeg", "this software is based in part on the work of the Independent JPEG Group", path.join(GFX, "image_formats/jpglib/README")]
];
const LINE = "=".repeat(78);
const licenses = "Kick Explorer is made with the software below. Each one keeps its own license.\n\n" +
  "VST is a registered trademark of Steinberg Media Technologies GmbH.\n\n" +
  PARTS.map(([name, note, file]) => `${LINE}\n${name}${note ? ": " + note : ""}\n${LINE}\n\n${read(file).trim()}\n`).join("\n\n");

const REPO = "https://github.com/Diee1/kick-explorer";
const install = `KICK EXPLORER ${version}
${REPO}


ENGLISH

1. Close your DAW.
2. Copy the whole "Kick Explorer.vst3" folder to
      C:\\Program Files\\Common Files\\VST3
   Windows will ask for permission.
3. Open your DAW and look for new plugins. In FL Studio:
   Options > Manage plugins > Find installed plugins.

"Kick Explorer.exe" is the same synth without a DAW: just open it. It isn't
digitally signed, so Windows may warn you the first time.

If the window comes up without the knobs, install WebView2 (free, from
Microsoft): https://developer.microsoft.com/microsoft-edge/webview2

If your DAW doesn't find the plugin, Windows 11 may be blocking it because it
isn't signed: look in Windows Security > App & browser control > Smart App
Control.


ESPAÑOL

1. Cerrá tu DAW.
2. Copiá la carpeta "Kick Explorer.vst3" entera en
      C:\\Program Files\\Common Files\\VST3
   Windows te va a pedir permiso.
3. Abrí tu DAW y buscá los plugins nuevos. En FL Studio:
   Options > Manage plugins > Find installed plugins.

"Kick Explorer.exe" es el mismo sintetizador sin DAW: se abre y listo. No tiene
firma digital, así que la primera vez Windows puede mostrarte un aviso.

Si la ventana aparece sin las perillas, instalá WebView2 (gratis, de Microsoft):
https://developer.microsoft.com/microsoft-edge/webview2

Si tu DAW no encuentra el plugin, puede que Windows 11 lo esté bloqueando porque
no tiene firma: fijate en Seguridad de Windows > Control de aplicaciones y
navegador > Control inteligente de aplicaciones (Smart App Control).


PORTUGUÊS

1. Feche o seu DAW.
2. Copie a pasta "Kick Explorer.vst3" inteira para
      C:\\Program Files\\Common Files\\VST3
   O Windows vai pedir permissão.
3. Abra o seu DAW e procure os plugins novos. No FL Studio:
   Options > Manage plugins > Find installed plugins.

"Kick Explorer.exe" é o mesmo sintetizador sem DAW: é só abrir. Ele não tem
assinatura digital, então na primeira vez o Windows pode mostrar um aviso.

Se a janela aparecer sem os botões, instale o WebView2 (grátis, da Microsoft):
https://developer.microsoft.com/microsoft-edge/webview2

Se o seu DAW não encontrar o plugin, pode ser que o Windows 11 esteja bloqueando
porque ele não tem assinatura: veja em Segurança do Windows > Controle de
aplicativos e do navegador > Controle inteligente de aplicativos (Smart App
Control).


Free software under the AGPL-3.0 (LICENSE.txt). The source code of this version
is at ${REPO}/tree/v${version}
`;

const art = path.join(BUILD, "plugin/KickExplorer_artefacts/Release"), vst3 = path.join(art, "VST3/Kick Explorer.vst3"), exe = path.join(art, "Standalone/Kick Explorer.exe");
for(const f of [vst3, exe]) if(!fs.existsSync(f)){ console.error("Build it first: there is no " + f); process.exit(1); }
const name = `Kick-Explorer-${version}-Windows`, stage = path.join(fs.mkdtempSync(path.join(os.tmpdir(), "kxzip-")), name), zip = path.join(OUT, name + ".zip");
const text = (f, s) => fs.writeFileSync(path.join(stage, f), "\uFEFF" + s.replace(/\n/g, "\r\n"));           /* for Notepad */
fs.mkdirSync(stage); fs.mkdirSync(OUT, { recursive:true });
fs.cpSync(vst3, path.join(stage, "Kick Explorer.vst3"), { recursive:true }); fs.copyFileSync(exe, path.join(stage, "Kick Explorer.exe"));
text("INSTALL.txt", install); text("LICENSE.txt", read(path.join(ROOT, "LICENSE.md"))); text("THIRD_PARTY_LICENSES.txt", licenses);
execFileSync("cmake", ["-E", "tar", "cf", zip, "--format=zip", name], { cwd:path.dirname(stage), stdio:"inherit" });
console.log(`${zip} (${(fs.statSync(zip).size / 1048576).toFixed(1)} MB)`);
