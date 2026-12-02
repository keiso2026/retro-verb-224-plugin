# Retro Verb 224 - progress notes

- 2026-12-03: v1.0.0 project created at ~/workspace/vst-retro-verb-224/
  - Vendor keiso, manufacturer Keis, plugin code RV24, bundle ID
    com.keiso.retroverb224, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb 224" only - no "Lexicon", no vendor name in the GUI.
  - Spec confirmed by user on 2026-12-02 (SPEC.md). Series: Retro Verb
    (480 = RV48 / QRS = RVQR / RM = RVRM are future members).
  - DSP (Source/Verb224Reverb.h, original implementation): simplified
    Lexicon-type tank - input bandwidth limit (~15 kHz), tapped early
    reflections, 4 diffusion allpasses, cross-coupled feedback tank
    whose first allpass per branch is modulated. Chorus knob scales
    the modulation depth (0 % = exactly no modulation). Programs
    (Small Hall / Large Hall / Vocal Plate / Room) switch tank tuning
    only: effective delay lengths, diffusion scaling, modulation
    scaling, ER/tank balance. Damping = feedback lowpass, Bass Decay
    = low-band decay multiplier. No Freeze / Gate / Vintage
    degradation. Mix default 100 % (user uses sends). ON/OFF ~40 ms
    crossfade, DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project())
    and in the workflow configure step; runner macos-15-intel; workflow
    .github/workflows/build-mac.yml with the strict vtool minos check
    (FAILS if a value is empty/unparseable; limits Intel 10.13 /
    arm64 11.0), artifact name RetroVerb224-macOS. Workflow YAML parses
    (verified with PyYAML).
  - LICENSE: AGPL-3.0 full text, copied from vst-retro-verb-rm and
    verified identical (md5 eb1e647870add0502f8f010b19de32af for both).
    README licence section states Copyright (C) 2026 keiso and JUCE 8
    used under AGPLv3.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's _deps/juce-src,
    JUCE 8.0.10); the shipped CMakeLists still fetches JUCE 8.0.10
    itself on GitHub Actions.
  - `cmake --build build` (Release, tests ON) succeeded with no errors:
    VST3 ("Retro Verb 224.vst3", .so 4.9 MB), Standalone ("Retro Verb
    224", 5.6 MB) and the RetroVerb224Test harness all built. Code
    check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0):
    ALL 15 checks PASSED (final run; measured values below).
    - Small Hall: Decay 0.5 s -> -60 dB tail 1.07 s; Decay 2.0 s ->
      2.20 s (monotonic with Decay; the 0.5 s value measures long
      because the window-RMS method counts the density build-up -
      sanity range, same behaviour as Simple Plate / Retro Verb RM).
      Peaks 0.058, finite. Stereo diff/out RMS = 1.41 (uncorrelated).
    - Programs at Decay 2.0 s, Chorus 0: render diff vs Small Hall
      Room 0.00078 / Large Hall 0.00079 / Vocal Plate 0.00082 against
      base out RMS 0.00062 (all > 0.3 x) - tank tuning audibly switches.
    - Chorus 80 vs 0: diff 0.00055 = 0.89 x out RMS (modulation
      clearly present), peak 0.058, finite.
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at unity,
      no reverb tail). All renders finite (no NaN/inf).
  - One real DSP design flaw was found and fixed during testing (not
    a test calibration error): the first Chorus run differed from
    Chorus 0 by only 0.036 x out RMS. Two causes in Verb224Reverb:
    (1) the modulated allpass read position was clamped at
    length-1, flattening the positive half of the LFO sweep whatever
    the depth; (2) the depth (max ~23 samples at 48 kHz) and LFO
    rates (0.27/0.39 Hz) were too small to matter - about 1.4 cents
    of pitch wobble. Fix: the sweep is now centred inside the line
    (base = length-1-depth), max depth is 30 x (fs/29761) samples
    (~48 samples at 48 kHz) and the LFO rates are 0.55/0.83 Hz.
    After the fix the direct DSP probe measured diff/base = 0.82
    and the processor-level test passes at 0.89 x. No test
    thresholds were changed.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6
    + row B 98 = 328, y 16..344. Selector row: 64+6+170+12+56+6+190
    +76 (toggle) = 580 <= 648. Row A: Decay 200 + gap 12 + 3 x 145
    = 647 <= 648. Row B: 7 x 92 = 644 <= 648; row B text boxes are
    72 wide, inside the 92-wide columns. Version label sits at
    y 364..378, below the content area (ends 344). No overflow.
- GitHub upload set for the new repo keiso2026/retro-verb-224-plugin
  (repo path = local path below; build/, configure.log, build.log,
  build2.log and test.log are excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/Verb224Reverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: PENDING - needs the signed-in browser
  route (same as Simple Plate / Retro Verb RM / Retro Verb QR).
  Checked 2026-12-03 by the build subagent: GitHub connector status
  is not_connected and `gh auth status` is not logged in, and a
  generic subagent cannot operate the live browser. The parent agent
  should create keiso2026/retro-verb-224-plugin (Public) in the
  signed-in browser, upload the 13 files listed above (LICENSE can
  also be copied from the sister repo retro-verb-rm-plugin), verify
  all files are present, then confirm Actions Run #1: success on
  macos-15-intel, artifact RetroVerb224-macOS containing VST3 + AU,
  and the vtool minos values actually printed in the log (VST3 / AU /
  Standalone, Intel 10.13 / arm64 11.0 expected). The workflow is
  already pinned to macos-15-intel, so no runner switch is needed.
- DAW check by user: not yet.
