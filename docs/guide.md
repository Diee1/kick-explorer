# How to build a kick

[En español](guide.es.md) · [Every knob](knobs.md)

## The three parts

**Transient: the first 30 ms.** It's what makes you say "there's the kick". It has four pieces: the *knock* (a short, woody tac), the *click* (a burst of noise), the *tick* (a tuned beep, off in the presets) and the *punch*, which pushes the start louder than the rest.

**Body: the note and the weight.** A sine wave that starts high and falls to its note. That fall is the "tuk". In Diee Kick with the key in F it goes from 239 Hz to 43.7 Hz, and it takes almost 190 ms to get within a semitone of its note. That's why the start decides so much of the character, and the end decides how it sits with the bass.

**Tail: the sub that stays.** The three presets come with it off, because a long sub and a bassline fight for the same place.

## Say it, then move it

I measured the numbers on Diee Kick, in F. In Rolling and Warehouse the change goes the same way, by a different amount.

| What you want | What to move | What it did |
|---|---|---|
| "It fights with the bass" | **Volume › Decay** down, or **Curve** up | Decay from 604 to 400 ms: 5 dB less after the first sixteenth note, at 130 BPM |
| "I want a clean gap for the bass" | **Volume › Cut**, at the first dashed line of the wave | 18 dB less after that point |
| "It needs weight" | **Volume › Hold** up, or **Curve** down | Hold from 0 to 100 ms: almost 5 dB more after the first sixteenth |
| "The attack is dull" | **Click › Tone** up | From 523 to 3000 Hz: 12 dB more above 2 kHz in the first 30 ms |
| "Too much click", "too bright" | **Click › Level** down, or **Filters › Low-pass** down | Low-pass at 1 kHz: 9 dB less above 2 kHz |
| "I want more knock" | **Knock › Level** up. If you barely notice, halve **Punch › Amount** first | The start was already full. With half the punch, the same turn of the Knock does more than twice as much |
| "It disappears on a phone" | **Tone › Start pitch** up, or **Saturation › Texture hardness** up | Start pitch from 268 to 500 Hz: 5 dB more above 200 Hz, which is what a small speaker plays |
| "Dirtier, harder" | **Saturation › Texture hardness** up, or **Type** on Fold | Texture hardness from 0 to 12 dB: over 5 dB more harmonics in the body |
| "Rounder" | **Tone › Start pitch** down | From 268 to 150 Hz: 2 dB less above 200 Hz |
| "Louder" | **Clipper › Amount** up | 4 dB more: it sounds 1.3 dB louder with the same peak |
| "I changed the key and it's too high" | **Key › Tune to** on Fifth, or **Octave** down | In C the kick ends at 65 Hz; tuned to the fifth, at 49 Hz |

Three habits that help:

- **Compare at the same volume.** Louder always seems better. Every kick comes out with the same peak, but not with the same loudness.
- **Lock before you explore.** If the transient is right, close its padlock and flip through presets: only the rest changes.
- **Listen to one part alone** with the *Listen* buttons above the wave, and then go back to the whole kick.

## Ask an AI

A recipe is text, so any AI chat can write one. Lock what you don't want to lose, press **Copy**, and send this with your recipe and [the list of knobs](knobs.md):

> I'm shaping a kick drum with Kick Explorer, a synthesizer. Below is the list of its knobs, with their ranges, and my current recipe. I want this: **(say it in your words: "drier", "more wood", "leave room for a rolling bass at 132 BPM")**. Give me the complete recipe back, in the same JSON format, changing only what's needed. Then tell me in two lines what you moved and what I should listen for.

Copy the whole answer and press **Paste**: Kick Explorer finds the recipe in the text, and anything out of range goes to the nearest valid value. If you don't like it, **Ctrl+Z**.

The AI can't hear your kick. It knows what each knob does, and your ears decide.
