# Every knob

This list is what recipes are written with. A recipe is text: **Copy** puts it on the clipboard and **Paste** applies it.

```json
{ "kickexplorer": 1, "name": "My kick", "params": { "dec": 400, "cut": 330, "g_lev": 4 } }
```

- Whatever a recipe doesn't mention goes to its **Neutral** value. To change one thing, start from a full recipe.
- Values outside the range are moved to the nearest end.
- Switches: 1 is on, 0 is off.
- Presets never change the key. A recipe you paste does, if it brings one.
- What is locked with a padlock doesn't move.

How the sound is made, step by step: [`engine/KXSynth.cpp`](../engine/KXSynth.cpp). Which one to move for what you want to hear: [the guide](guide.md).

## Knock (switch: `g_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `g_lev` | Level | -60 to 30 dB | -60 | -1.1 | The “tac” of the first milliseconds, like a knuckle on wood. If it doesn't come out, lower Punch: the start is already full. |
| `g_f` | Pitch | 150 to 5000 Hz | 1000 | 1007 | The note of the tac. Lower sounds like a thick board; higher, like a stick. |
| `g_n` | Resonances | 1 to 4 | 3 | 4 | One sounds like a beep; three or four, like a real object. |
| `g_spr` | Spread | 1.05 to 3 × | 1.6 | 1.6 | Close together they sound like a drum; far apart, more like metal. |
| `g_tilt` | Low / high | -100 to 100 % | -30 | -30 | Which resonances weigh more: the low ones (wood) or the high ones (edge). |
| `g_dec` | Length | 1 to 80 ms | 10 | 10 | Short is a dry hit; long starts to sound like a note. |
| `g_damp` | Highs fade first | 0 to 2 | 1 | 1 | In real wood the highs die first. At zero it sounds more like metal. |
| `g_noise` | Noise | 0 to 100 % | 30 | 30 | From a clean tone (tock) to noise (chss). |
| `g_q` | Noise focus | 1 to 40 | 8 | 8 | High whistles on the note; low is more air. |
| `g_bend` | Pitch drop | 0 to 24 st | 4 | 4 | How many semitones it falls right at the start: the feeling of impact. |
| `g_bt` | Drop time | 0.2 to 30 ms | 2 | 2 | How long that fall takes. Shorter is drier. |
| `g_att` | Attack | 0 to 5 ms | 0.1 | 0.1 | At zero it comes in at once; a touch more rounds it. |
| `g_sat` | Hardness | 0 to 30 dB | 0 | 0 | Saturates only the tac, without touching the body. |
| `g_tune` | Tuning | 0 Free, 1 To scale | 1 | 1 | To scale: with a key on, every resonance lands on a note of the scale. |
| `g_pre` | Saturate with body | 0 No, 1 Yes | 0 | 0 | No: it rides clean on top of the body. Yes: it goes through the same saturation and sticks to it. |

## Click (switch: `c_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `click` | Level | -60 to 30 dB | -24 | 5.4 | A short burst of noise: air and edge for the attack. |
| `cdur` | Length | 0.2 to 150 ms | 3 | 50 | Short is a click; long, a breath. |
| `cflt` | Filter | 0 Band-pass, 1 High + low cut | 0 | 0 | Band-pass: the noise sits around one tone. High + low cut: you choose from where to where. |
| `ctone` | Tone | 100 to 16000 Hz | 4000 | 523 | Where the noise sits. Low fattens, high adds sparkle. With a key it goes to the nearest note of the scale. |
| `cq` | Focus | 0.3 to 30 | 0.7 | 1.46 | High sounds like a note; low, like air. |
| `nhp` | From | 50 to 16000 Hz | 1000 | 200 | Removes the noise below this frequency. |
| `nlp` | Up to | 200 to 20000 Hz | 16000 | 1000 | Removes the noise above this frequency. |

## Tick (switch: `ton`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `tlev` | Level | -60 to 24 dB | -60 | -60 | A tuned, very short beep that defines the attack. |
| `tfreq` | Pitch | 200 to 8000 Hz | 2500 | 500 | The note of the beep. With a key it goes to the nearest root. |
| `tdur` | Length | 0.3 to 40 ms | 2 | 8 | How long it takes to fade out. |
| `tsq` | Shape | 0 to 100 % | 0 | 100 | From sine (round) to square (rough). |
| `tsw` | Sweep | 1 to 4 × | 1 | 1 | How much higher it starts before falling to its note. |

## Punch (switch: `p_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `plev` | Amount | 0 to 36 dB | 0 | 14.2 | Pushes the start louder than the rest. With a lot of saturation it flattens out. |
| `pdur` | Length | 0.2 to 80 ms | 3 | 18.8 | How long the push lasts. |

## Tone

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `end` | End note | 30 to 120 Hz | 50 | 49 | The note the kick settles on. |
| `start` | Start pitch | 40 to 2000 Hz | 300 | 268 | Where the sweep starts. Higher is more “pew”; lower, rounder. |
| `t1` | Fast drop | 0.5 to 100 ms | 8 | 31.9 | The first fall of the pitch: it shapes the attack. |
| `t2` | Slow drop | 5 to 600 ms | 60 | 47 | The second fall: it gives body to the “tuk”. |
| `mix` | Fast drop amount | 0 to 100 % | 40 | 34 | How the sweep is shared between the two falls: the higher, the more the fast one does. |
| `trans` | Transpose | -12 to 12 st | 0 | 0 | Moves the whole kick up or down, in semitones. |
| `phase` | Start phase | 0 to 180 ° | 0 | 19 | Where in the wave it starts: it changes the first push of the speaker. |

## Volume

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `att` | Attack | 0 to 80 ms | 0.5 | 20 | How the body comes in. Around 20 ms leaves room for the knock. |
| `hold` | Hold | 0 to 1000 ms | 100 | 0 | How long it stays at full volume before falling. |
| `dec` | Decay | 10 to 2000 ms | 400 | 604 | How long the body lasts. It is what clashes with the bass the most. |
| `curve` | Curve | 0.2 to 8 × | 1 | 3.02 | High falls right away; low holds and drops at the end. |
| `cut` | Cut | 0 to 2000 ms | 0 | 776 | Ends the kick dry at this point, to leave room for the bass. At zero there is no cut. |

## Saturation (switch: `s_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `drive` | Amount | 0 to 36 dB | 6 | 2.1 | More harmonics and density: it sounds louder without raising the peak. |
| `dtype` | Type | 0 Soft, 1 Hard, 2 Fold | 0 | 1 | Soft rounds the wave, Hard clips it, Fold bends the tips back. |
| `asym` | Asymmetry | -100 to 100 % | 0 | 0 | Adds even harmonics: a warmer tone. |
| `grit` | Texture | 0 to 100 % | 0 | 100 | Saturates the note before its volume: the color stays through the whole decay. |
| `gdrive` | Texture hardness | 0 to 36 dB | 12 | 0 | How hard the texture bites. |

## Filters (switch: `f_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `hp` | High-pass | 10 to 300 Hz | 20 | 10 | Removes lows that take up volume and can't be heard. |
| `lp` | Low-pass | 200 to 20000 Hz | 16000 | 20000 | Lower it for a darker kick. |

## Room (switch: `r_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `room` | Amount | 0 to 100 % | 0 | 2 | A short stereo space; the sub stays mono. 2 or 3% is usually enough. |
| `rtime` | Time | 50 to 2000 ms | 400 | 2000 | How long the space rings. |
| `rsize` | Size | 30 to 150 % | 70 | 150 | Small sounds like a box; large, like a hall. |
| `rtone` | Brightness | 500 to 16000 Hz | 5000 | 16000 | How bright the space is. |
| `rtune` | Resonances | 0 Free, 1 In key | 0 | 0 | In key: the space rings on notes of the scale. |

## Tail (switch: `cl_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `cl_lev` | Level | -60 to 12 dB | -60 | -60 | The sub that stays after the body. It is the first thing to clash with the bass. |
| `cl_from` | Starts at | 0 to 400 ms | 60 | 60 | When it comes in, counting from the hit. |
| `cl_xf` | Fade in | 1 to 200 ms | 30 | 30 | How softly it comes in. |
| `cl_hold` | Hold | 0 to 1000 ms | 120 | 120 | How long it stays at full volume before falling. |
| `cl_dec` | Decay | 10 to 2000 ms | 300 | 300 | How long it takes to fade out. |
| `cl_curve` | Curve | 0.2 to 8 × | 2 | 2 | High falls right away; low holds and drops at the end. |
| `cl_hp` | High-pass | 10 to 150 Hz | 10 | 10 | Thins out the sub so it doesn't fight the bass. |
| `cl_sat` | Saturation | 0 to 24 dB | 0 | 0 | Adds harmonics, so the tail is also heard on small speakers. |

## Clipper (switch: `m_on`)

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `m_clip` | Amount | 0 to 24 dB | 0 | 1.6 | Shaves the peaks of the whole kick: louder and tighter. |
| `m_ctype` | Type | 0 Soft, 1 Hard | 0 | 1 | Soft rounds the peaks; Hard cuts them flat. |

## Key and output

| ID | Knob | Range | Neutral | Diee Kick | What you hear |
|---|---|---|---|---|---|
| `key` | Key | 0 Free, 1 C, 2 C#, 3 D, 4 D#, 5 E, 6 F, 7 F#, 8 G, 9 G#, 10 A, 11 A#, 12 B | 0 | 6 | The note of your track. Everything that sounds like a note moves with it. |
| `kmode` | Mode | 0 Minor, 1 Major | 0 | 0 | The scale followed by the knock, the click and the room. |
| `ktgt` | Tune to | 0 Root, 1 Fifth | 0 | 0 | The fifth helps when the root ends up too high. |
| `koct` | Octave | -1 to 1 | 0 | 0 | Moves the whole kick an octave down or up. |
| `mon` | Listen | 0 Everything, 1 Knock, 2 Body, 3 Tail | 0 | 0 | One part alone, at its level in the mix (click, tick and punch go with the body). The WAV is saved the way you hear it. |
