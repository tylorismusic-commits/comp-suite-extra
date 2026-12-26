# Comp Suite Extra

**Version 0.2.0 · open alpha** · GPL-3.0-or-later

> **Open alpha.** The nine EXTRA models are circuit-informed originals, tuned
> against reference plug-ins and published specs where available and finalised
> by ear. Expect behaviour and presets to still move; feedback, measurements
> and bug reports are welcome.

Comp Suite Extra is the companion plug-in to Comp Suite: the same engine,
and nine compressor/limiter models that are rarely modelled anywhere. It
builds as its own CLAP and LV2 plug-in (`CompSuiteExtra.clap`,
`comp-suite-extra.lv2`) and installs alongside Comp Suite, so both can be
used in the same session. The ten Comp Suite classics stay in Comp Suite
itself; this plug-in carries only the nine EXTRA models.

The nine EXTRA models are **circuit-informed originals**, not clones or
measured emulations of any hardware. They are built from published
descriptions of the hardware's topology — gain cell, detector, side-chain,
transformers and time constants — and then tuned by measurement and ear
against programme material and, where available, reference plug-ins.

Tuning references used (measured with `tools/ref_tune.py` on the same test
signals):

- **670** — tuned against IK Multimedia's T-RackS VC-670: static curve, the
  six time-constant positions, input/threshold interaction and harmonic
  levels are matched within a few tenths of a dB.
- **160** — tuned against Riverflux Audio's RF-16VU COMP: threshold scale,
  1:1–30:1 compression law, hard knee, attack/release and harmonics.
- **2254** — ballpark-tuned against the compressor section of IK
  Multimedia's British Channel (Analog Obsession's installed BritChannel is
  a preamp/EQ with no compressor section): threshold scale, the gentler
  effective ratio curve, attack/release ranges and a very clean harmonic
  profile.
- **STA** — Gates documentation: 3.3:1, 25–75 ms attack, 0.4–11 s recovery
  with a long tail.
- **436** — Altec 436C documentation: 2:1–4:1, fixed 50 ms attack, 0.3–1.3 s
  release.
- **864** — Federal AM-864U notes: 10:1 limiting, fixed attack and a slow
  (~2 s) release.
- **Twin 78** — 1178-family FET behaviour: 20 µs–2 ms attack, 50 ms–2 s
  release, shared ratio ladder, dual/linked detection.
- **DS1** — Drawmer VCA conventions: 0.1–50 ms attack, 50 ms–2 s release,
  optional program-dependent auto release.
- **Mini** — no reference; voiced from the description of the unit's fast
  solid-state limiting and crunchy upper-mid presence.

## Tabs

| Tab | Hardware family (docs only) | Controls | Character |
|---|---|---|---|
| **670** | Fairchild 670 stereo vari-mu | Input, Threshold, Time Const (6 positions), Link, Output | Slow stereo vari-mu glue; fastest position is crisp, slowest smooths a phrase |
| **160** | dbx 160 feed-forward RMS VCA | Threshold, Compression, Over Easy, Output | Hard-knee RMS leveling to soft-knee OverEasy |
| **Twin 78** | Urei 1178 two-channel FET | Input, Ratio, Attack, Release, Link, Output | Cleaner, wider-band FET; dual mono to linked |
| **2254** | Neve 2254 diode-bridge | Threshold, Ratio, Attack, Release, Make-up, SC HPF, Limiter | Class-A iron and diode bridge, with a switchable fast limiter section |
| **STA** | Gates STA-Level vari-mu | Input, Recovery, Output | Slow, program-dependent vari-mu leveler with a two-stage recovery tail |
| **436** | Altec 436 vari-mu | Input, Recovery, Compress/Limit, Output | Push-pull vari-mu; thick core colour when driven |
| **864** | Federal AM864U broadcast limiter | Input, Bias, Output | Fast broadcast limiting; Bias moves threshold and grit together |
| **Mini** | Allen & Heath Mini Limiter | Drive, Crunch, Output | Fast solid-state vocal limiter with crunch and a presence lift |
| **DS1** | Drawmer DS-1 VCA | Threshold, Ratio, Attack, Release, Auto/Man, Output | Feed-forward VCA with optional depth-dependent auto release |

The hardware names appear here and in the model headers only; the plug-in's
tabs use the short code names above.

### Control notes

- **670** — Time Const is a six-position switch: 0.2 ms/0.3 s, 0.2 ms/0.8 s,
  1 ms/2 s, 2 ms/5 s, 4 ms/10 s, 8 ms/20 s (attack/release). Link is Dual
  Mono at minimum and fully stereo-linked at maximum.
- **160** — Compression spans 1:1 to 20:1 across the shared ratio ladder.
  Over Easy sets 0–12 dB of soft knee; fully anticlockwise is the hard-knee
  behaviour. The detector is RMS with a fast attack and 120 ms release.
- **Twin 78** — Attack 0.05–5 ms, Release 50 ms–2 s. Threshold is fixed after
  Input drive, as on the hardware.
- **2254** — Attack 0.1–20 ms, Release 50 ms–3 s. Side-chain HPF runs 20 Hz to
  400 Hz with 120 Hz at noon. The Limiter toggle (Output page) adds the fast
  limiter section after the compressor; it is separate from the global
  Limiter in the right-hand column.
- **STA** — Input drives the tube pair; Recovery runs 0.25–4 s with a
  two-stage tail. Ratio (about 2.5:1) and threshold are fixed.
- **436** — Recovery 0.15–3 s. Compress/Limit switches ratio and knee;
  attack also speeds up as drive rises.
- **864** — Bias anticlockwise is the early-conducting, grittier setting;
  clockwise raises the threshold and cleans the stage. Attack and release are
  fixed (about 3 ms / 220 ms with a tail).
- **Mini** — Drive sets how hard the limiter is pushed; Crunch sets
  output-stage saturation and the amount of presence lift around 3 kHz.
- **DS1** — Auto release makes recovery slower the further the signal sits
  over threshold (manual at MAN).

## Features carried over from Comp Suite

- Oversampling Off / 2× / 4× across the whole path, latency reported to the
  host (2× adds 30 samples, 4× adds 45 at the host rate).
- Global output limiter with true-peak detection, auto make-up, parallel mix,
  external side-chain and stereo / M/S / Mid / Side processing.
- Stereo L/R input and output meters, gain-reduction meter, GR history,
  VU and transfer-curve displays.
- 76 factory presets (the original 49 plus 27 for the EXTRA models) and a
  user preset bank.
- REAPER embedded TCP/MCP mixer strip, LV2 X11 UI, Harrisons inline display,
  and Suite Control insert support on the peer bus.
- Level-matched at noon: every model lands within about 3 dB of the others
  on programme-like material, so switching tabs changes the sound, not the
  monitoring level.

## Building

Requires CMake 3.16+, a C++17 compiler, pkg-config, cairo, freetype2, LV2
headers, X11 (for the editor) and `lilv` for the LV2 host test.

```sh
# third_party/hearth-dsp is a submodule pointing at the hearth-dsp repo
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

`hearth-dsp` must include the Comp Suite EXTRA models
(`include/hdsp/modules/comp/extra.hpp`, added in hearth-dsp 0.6.0).

## Installing

```sh
cmake --install build --prefix ~/.local
# or copy the built bundles directly:
cp build/clap/CompSuiteExtra.clap ~/.clap/
cp -r build/clap/CompSuiteExtra.resources ~/.clap/
cp -r build/lv2/comp-suite-extra.lv2 ~/.lv2/
```

For a system install the default prefix is `/usr/local` and the CLAP/LV2
search directories are `/usr/local/lib/clap` and
`/usr/local/lib/lv2/comp-suite-extra.lv2`.

## Layout

- `src/dsp/` — engine and `extra_models.hpp`, which adapts the nine model
  headers from hearth-dsp.
- `third_party/hearth-dsp/` — shared DSP; the EXTRA model code lives in
  `include/hdsp/modules/comp/` and its tests in `tests/test_extras.cpp`.
- `src/ui/panel.cpp` — faceplates, controls and editor.
- `src/clap/` — CLAP plug-in, embedded REAPER strip and Suite Control peer.
- `src/comp_suite_lv2.cpp`, `src/ui/lv2_ui.cpp` — LV2 plug-in and UI.
- `test/`, `tools/` — test suite, LV2 metadata generator, calibration aid.

Comp Suite Extra is derived from Comp Suite (also GPL-3.0-or-later) and keeps
its licence, architecture and conventions.
