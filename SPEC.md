# Retro Verb 224 - Specification v1.0 (Confirmed)

Status: Confirmed by user on 2026-12-02 ("recommended plan", name
"Retro Verb 224" chosen by user on 2026-12-02). Not yet built.
Date: 2026-12-02

## 1. Basic Information
- Name: Retro Verb 224
- Series: Retro Verb (reverb series, separate from the Simple series)
  - Future members (planned, not yet specified):
    Retro Verb 480 (code RV48, Lexicon 480L type),
    Retro Verb QRS (code RVQR, Quantec QRS type),
    Retro Verb RMX16 (code RVRM, AMS RMX16 type)
- Type: Digital hall / plate reverb effect (Lexicon 224 type). The
  product name and GUI do not use "Lexicon" (trademark); Lexicon 224
  is the sonic model only.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RV24
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.retroverb224
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 (LICENSE file and README licence section, same as all
  other keiso plugins)

## 2. What is modelled from the Lexicon 224
- An early digital reverb from 1978. Unlike modern high-resolution
  reverbs, its bandwidth is limited (about 15 kHz internally) and the
  tail is comparatively dark and dense.
- The signature trait is the chorusing modulation inside the reverb
  tank (modulated allpasses), which makes the tail slowly move and
  undulate. This is distinct from the metallic, immediately dense
  character of a plate (Simple Plate).
- The hardware is operated from the LARC remote: select a program,
  then adjust mainly Decay plus a few parameters. This layout is
  followed here.
- Target character: vocals and synth pads immediately sound like that
  era of digital reverb. An acoustically accurate large hall is NOT
  a goal.

Difference from Simple Plate: the plate is dense from the very start
and sits forward; this plugin starts sparser, is darker, and its tail
moves because of the modulation.

## 3. DSP
- Algorithm: simplified Lexicon-type tank - modulated allpass network
  plus a cross-coupled feedback loop (not the Dattorro plate design).
- Internal bandwidth is tuned dark inside the tank, separately from
  the user-facing High Cut control.
- Modulation: exposed as a user knob (Chorus), because it is the
  signature of the 224. This differs from Simple Plate, where
  modulation is internal only.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay.
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Programs (v1.0: 4 programs)
Program changes only switch the tank tuning (sizes, diffusion and
modulation depth scaling). Parameters stay as set by the user.
- Small Hall (default)
- Large Hall
- Vocal Plate
- Room

Not in v1.0: the full 8 programs of the hardware / UAD version.

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | 4 programs         | Small Hall | See section 4 |
| Pre-Delay    | 0-250 ms           | 20 ms   | |
| Decay        | 0.3-12.0 s (log)   | 2.5 s   | Main control |
| Bass Decay   | 0.5-2.0 x          | 1.0 x   | Low-frequency decay multiplier (LARC Bass RT equivalent) |
| Damping      | 2-16 kHz equiv.    | 7 kHz   | High-frequency decay / darkness |
| Diffusion    | 0-100 %            | 70 %    | Lower values sound grainier |
| Chorus       | 0-100 %            | 35 %    | Tank modulation depth, 0 = no modulation |
| Low Cut      | 20-500 Hz          | 80 Hz   | Input side |
| High Cut     | 4-20 kHz           | 12 kHz  | 224 character sits around 12 kHz |
| Width        | 0-100 %            | 100 %   | |
| Mix          | 0-100 %            | 100 %   | Default 100 %: user uses sends, not inserts (preference set 2026-12-02) |
| Output       | -24 to +12 dB      | 0 dB    | |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

Not in v1.0 (revisit in v1.1 or later if wanted):
Freeze, Gate, Ducking, Vintage degradation (12-bit / noise
emulation), the full 8 hardware programs, MIDI Learn.

Note on Vintage: the early-digital character is produced only by the
bandwidth limit and the modulation in v1.0. No bit reduction or added
noise, so that DAW checks are not confused by intentional noise.

## 6. Presets (applied only on selection, program included)
- Init: Small Hall, the defaults above
- Vocal Hall: Small Hall / Decay 2.8 s / Chorus 40 %
- 80s Plate: Vocal Plate / Decay 3.5 s / High Cut 10 kHz
- Small Room: Room / Decay 0.8 s
- Long Hall: Large Hall / Decay 6.0 s / Bass Decay 1.4 x

## 7. GUI
- Title: "Retro Verb 224" only (no developer name in the GUI)
- Layout (LARC-inspired): Program selector and a large Decay knob on
  the upper row; Bass Decay / Damping / Diffusion / Chorus on the
  lower row; Mix / Output / Width and ON/OFF on the right
- Version label: small, bottom-right, from the project version definition
- Size (proposed): about 680 x 380 px. Verify before delivery that no
  knob row or label overflows the window.

## 8. Confirmed decisions (2026-12-02)
1. Name is Retro Verb 224, code RV24. The reverb series name is
   "Retro Verb"; future 480 / QRS / RMX16 plugins use the same series
   name with codes RV48 / RVQR / RVRM.
2. Programs are the 4 listed in section 4 (not the full 8).
3. Chorus (modulation) has a user knob.
4. No Vintage degradation in v1.0.

## 9. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Decay/Damping/Chorus behaviour,
  ON/OFF click check) is still required after delivery; do not call the
  plugin finished before that confirmation.
