# Taking part

Issues and pull requests can be in English, Spanish or Portuguese. *Podés escribir en castellano. Pode escrever em português.*

You don't need to know how to program. A preset, a bug report or "this knob does nothing for me" helps as much as code.

## Presets

1. Make a kick you like in Kick Explorer. It can start from another preset.
2. Press **Copy** and paste the text in [a new preset issue](https://github.com/Diee1/kick-explorer/issues/new?template=2-preset.yml), with a name and a style.

If you'd rather send a pull request: save the recipe as `presets/NN-your-kick.json`, add `"author"` and `"style"` next to `"name"`, and run `node tools/presets.js`. It checks the file and puts it in the interface. Presets don't carry a key, because they never change the user's.

By sending a preset you agree to it being shared under the project's license. Only send recipes you made.

## Bugs

[The form](https://github.com/Diee1/kick-explorer/issues/new?template=1-bug.yml) asks for what's needed. The two things that help the most are the recipe (press **Copy**) and the exact steps.

## Translations

All the texts are in `TXT`, inside [`ui/kick-explorer.html`](ui/kick-explorer.html). The Portuguese one hasn't been reviewed by a native speaker yet, so corrections are very welcome. To add a language, copy the `en` block, translate it and add it to `TXT`: the button shows up on its own. `node tests/ui_test.js` tells you if a text is missing or doesn't fit.

## Code

How to build it is in the [README](README.md#build-it-yourself). To change the interface you don't need to build anything: open `ui/kick-explorer.html` in Edge or Chrome, edit it and reload.

The rules of the project are in [AGENTS.md](AGENTS.md). They're the same for people and for AI agents. The short version:

- The synth is written twice, in C++ and in JavaScript. A change goes in both, and `ctest` compares them.
- Old projects have to sound the same forever: parameter IDs never change, and new ones start neutral.
- Nothing gets allocated in the audio thread.
- Measure. If a change is about sound, say what you measured and what you heard.

Every pull request gets built and tested automatically. Before something big, open an issue so we can talk about it first.

## Good places to start

- Presets in other styles: tech house, afro house, hard techno, minimal.
- Trying it in Ableton, Bitwig, Reaper, Cubase or Studio One, and telling how it went.
- Reviewing the Portuguese texts.
- macOS and Linux: the engine builds without JUCE (`-DKX_PLUGIN=OFF`), so that's the first step.
- A digital signature, so Windows stops complaining. There are free programs for open source projects.
