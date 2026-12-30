# Kick Explorer

[![Build](https://github.com/Diee1/kick-explorer/actions/workflows/build.yml/badge.svg)](https://github.com/Diee1/kick-explorer/actions/workflows/build.yml)

A kick drum synthesizer for techno: a VST3 plugin and a standalone app for Windows, free and open source. Every kick is calculated from scratch. There are no samples inside, and no way to load one.

![Kick Explorer with the Diee Kick preset](docs/images/kick-explorer.png)

**[Download](https://github.com/Diee1/kick-explorer/releases)** · [Guide](docs/guide.md) · [Every knob](docs/knobs.md) · [En español](README.es.md)

I make techno and I wanted total freedom to shape my own sound, so I made my own audio engine. I started with what I see as the base of everything, the four to the floor, and Kick Explorer came out of those first prototypes: a place to build your own kick and take it apart, move each piece and hear what it does. It has a lot of knobs on purpose. If you need a kick in ten seconds, a sample pack is faster. If you want to know why yours works, this is for you.

https://github.com/user-attachments/assets/dea042ba-2643-47b0-9dc7-49322f71843c

## What you can do

- **Start from a kick that already works.** It comes with three presets, all techno: Diee Kick, Rolling and Warehouse.
- **Pick the key of your track.** The body, the knock and the click move to its notes. Changing presets never touches your key.
- **Work in the order you hear it:** transient, body and tail. Point at any knob and the line at the bottom tells you what you will hear.
- **Lock what you like.** Close the padlock of a knob, a block or a whole section and it stays put while you try other presets, undo, or compare A and B.
- **Drag the kick into your project** as a 24-bit WAV, or play it with MIDI. Any note plays the whole kick; pitch and velocity don't change it.
- **Share a kick as text.** Copy gives you the recipe and Paste loads it. An AI chat can write one too: [this is how](docs/guide.md#ask-an-ai).

The interface is in English, Spanish and Portuguese.

## Install

1. Download the zip from [Releases](https://github.com/Diee1/kick-explorer/releases) and unpack it.
2. Copy the whole `Kick Explorer.vst3` folder to `C:\Program Files\Common Files\VST3`.
3. Open your DAW and scan for new plugins. In FL Studio: *Options › Manage plugins › Find installed plugins*.

`Kick Explorer.exe` is the same synth without a DAW.

You need 64-bit Windows 10 or 11. So far I've only used it in FL Studio 21 on Windows 11. If you try it in another DAW, [tell me how it went](https://github.com/Diee1/kick-explorer/issues/new/choose).

**Windows may complain**, because the plugin isn't digitally signed yet:

- The first time you open `Kick Explorer.exe` you may get a warning.
- If your DAW doesn't find the plugin, check *Windows Security › App & browser control*. On some PCs, Smart App Control blocks plugins without a signature.

It has no account, no telemetry and no internet connection of its own. Your presets and WAVs go to `Documents\Kick Explorer`. To remove the plugin, delete its folder.

**Just want to hear it?** [Play it in your browser](https://diee1.github.io/kick-explorer/). It's the same synth, and there is nothing to install. It's more comfortable on a computer; on a phone, turn it sideways.

## Presets wanted, join in

The three presets are techno because that's what I make. If you made a kick you like, in any style, [share the recipe](https://github.com/Diee1/kick-explorer/issues/new?template=2-preset.yml) and it can come with the next version, with your name on it.

## Break it, criticize it, audit it, make it yours

This is my first public plugin. Use it, audit it, break it, tell me what's missing and what sounds wrong. Be as blunt as you want about the plugin, and respectful with people. [Open an issue](https://github.com/Diee1/kick-explorer/issues/new/choose) in English, Spanish or Portuguese.

To help with the code, the texts or the presets, start with [CONTRIBUTING.md](CONTRIBUTING.md).

## Build it yourself

You need Windows, Visual Studio 2022 or newer with the C++ tools, CMake 3.24 or newer, and Node.js 20 or newer for the tests.

```
git clone https://github.com/Diee1/kick-explorer
cd kick-explorer
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release -j4
powershell -ExecutionPolicy Bypass -File tools\install_vst3.ps1
```

The first `cmake` downloads JUCE and Microsoft's WebView2 SDK. The last line copies the plugin to the folder DAWs read, and Windows asks for permission.

Nobody has tried macOS or Linux yet. The synth in `engine/` is plain C++ with no Windows code, so it should be possible, and help is welcome.

## How was it made?

I decide everything it has to do, listen, test, and send it back to the agent when I want to change or personalize something, or when something isn't right. An AI agent (Claude Code) writes the code, under one rule: measure, don't guess. The synth exists twice, in C++ for the plugin and in JavaScript for the page, and a test checks that both make the same kick. Other tests click through the interface in a real browser, load the finished plugin the way a DAW does, and check that a project sounds the same after saving and opening it.

## Thank you!

- [JUCE](https://juce.com), the framework the plugin is built with, used under the AGPL-3.0.
- Jezar at Dreampoint, for Freeverb, which the room comes from.
- Robert Bristow-Johnson, for the *Audio EQ Cookbook*, which the filters come from.
- George Marsaglia, for xorshift, which the noise comes from.
- Steinberg, for the VST3 SDK. VST is a registered trademark of Steinberg Media Technologies GmbH.

## License

Copyright (C) 2026 Diee_1.

[AGPL-3.0](LICENSE.md). The kicks you make are yours, for any track, commercial or not. If you distribute a modified version of Kick Explorer, its code has to be open too, under the same license.

Made by [Diee_1](https://github.com/Diee1) in Mar del Plata, Argentina.
