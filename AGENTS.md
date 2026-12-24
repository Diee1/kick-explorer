# Kick Explorer

A kick synthesizer for techno: VST3 + Standalone (JUCE), and a web page that sounds the same. Everything is calculated; **there are no samples and none can be loaded**. It's for people who want to understand and explore a kick, not download one.

These rules are for anyone who changes the code, person or AI agent.

## What's here

| Folder | What's in it |
|---|---|
| `engine/` | The synthesizer in C++ (`KXSynth`, namespace `kx`) and the host's parameter table (`KXParams`), without JUCE. |
| `ui/kick-explorer.html` | The web page and the plugin's interface: a single file, with the synthesizer in JavaScript (`KX_SYNTH`), the texts in English, Spanish and Portuguese (`TXT`) and the interface. |
| `plugin/` | The plugin (JUCE 9.0.4). `KXProcessor`: the sound and what's saved with the project. `KXEditor`: the window, which is the page in WebView2 plus a native strip (drag the kick to the DAW, Save WAV, Open folder, Output). `KXFiles`: the user's presets, WAVs and error log on disk. |
| `presets/` | One `.json` per preset. `node tools/presets.js` checks them and copies them into the page. |
| `docs/` | The guide, written by hand, and the list of knobs, written by `node tools/knobs.js` from the page's texts. |
| `tests/` | `kx_test` (engine and table), `check_js.js` (the page sounds the same as the engine), `ui_test.js` (the interface in Edge or Chrome without a window, with a simulated mouse), `kx_plugintest` (the processor, and the finished `.vst3` loaded in a host) and `vst3_test.js` (the `.vst3` with its window open, driven with clicks; `--shots folder` takes pictures). |
| `tools/` | `presets.js`, `knobs.js`, `package.js` (the zip people download) and `install_vst3.ps1` (copies the VST3 to the folder DAWs read; Windows asks for permission). |

## Build and test

```
cmake -S . -B build                      (the first time it downloads JUCE and the WebView2 SDK; with your own JUCE: -DFETCHCONTENT_SOURCE_DIR_JUCE=path)
cmake --build build --config Release
ctest --test-dir build -C Release -j4
powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
```

The plugin keeps presets and WAVs in `Documents\Kick Explorer`, and settings and `ui.log` (interface errors) in `%APPDATA%\Kick Explorer`.

## Rules

1. **The synthesizer is written twice** (C++ and JavaScript) and both have to give the same result: if you change one, change the other and run `ctest`. Same order of operations, `/fp:precise`.
2. **Parameter IDs are fixed** (`tests/param_ids.txt`): never renamed, removed or reordered. New ones go at the end, with a neutral value, so old projects and recipes sound the same.
3. **The sound never changes silently**: `tests/sound.txt` keeps samples of 30 recipes, and a test compares them.
4. **No memory allocation in the audio thread.**
5. **Every text in the interface is in all three languages**, short and in a musician's words: what you hear, not how it's done. `ui_test.js` says if one is missing or doesn't fit. Don't promise an effect you haven't measured.
6. **Padlocks**: nothing in the interface moves what is locked (mouse, presets, paste, undo, A/B); the DAW's automation does. Presets never change the key.
7. A knob that changes nothing at the moment is dimmed and says why (`why()`); `ui_test.js` checks that it's true.
8. **In the plugin, the DAW's parameters are in charge**; the page shows them and moves them. What they tell each other is explained in the page, under "the bridge to the plugin". For the DAW, the parameters are a list without groups, in the order of the table.
9. **Changing a preset is a single change**: the kick is calculated once all the knobs have arrived (`Hold`), never halfway. While the song plays, choosing a preset doesn't trigger a hit: you hear it on the next one.
10. **An exported WAV is never overwritten**: projects use it by its path.
11. The tests use `KICK_EXPLORER_HOME` (a temporary folder): they don't touch anyone's presets or settings.
12. **No third-party kicks, samples or libraries**: don't add them, and don't name them in the code, the recipes or the texts.

## Releasing a version

1. Change the version in `CMakeLists.txt` and in the page (`data-n="Kick Explorer x.y.z"`; a test checks that they match), and write `CHANGELOG.md`.
2. Commit, push, and wait for the build to pass.
3. `git tag vX.Y.Z` and push the tag: GitHub builds it and leaves a draft release with the zip, ready to review and publish.
