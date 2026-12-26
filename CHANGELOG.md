# Changelog

## 0.2.0 — 2026-12-25 (open alpha)

### Changed

- **Nine models only.** Comp Suite Extra now carries just its own nine EXTRA
  models (670, 160, Twin 78, 2254, STA, 436, 864, Mini, DS1); the ten Comp
  Suite classics stay in Comp Suite. The model/parameter tables, faceplates,
  presets, TTL metadata and tests were trimmed to match. Presets are now the
  27 EXTRA presets, with model numbers 0-8.
- **Per-model MCP/TCP embedded UI.** The REAPER embedded strip now gives each
  EXTRA model its own controls, faceplate colours and output section (2254
  shows make-up and the limiter toggle rather than an output fader) instead
  of falling back to one shared layout.
- **Per-model editor knobs.** All nine faceplates use a skin-driven knob
  renderer (cap, skirt, knurl, indicator colours from the model's skin) and a
  simplified toggle/pill renderer.

### Tuning

- **670 tuned to IK Multimedia T-RackS VC-670** (same test signals, measured
  with `tools/ref_tune.py`): input gain −10…+10 dB with the reference's quiet
  gain, threshold on the hardware 0–10 sensitivity scale (higher = lower
  threshold), 3.6–6:1 with a 6 dB knee as the threshold rises, output
  −15…+15 dB, six time-constant positions recalibrated (attack ≈ 1 ms,
  release 0.1 / 0.1 / 0.35 / 0.95 / 1.8 s and a slow two-stage tail on
  position 6), and much lower harmonic colour (H2 ≈ −61 dB, H3 ≈ −71 dB).
- **160 tuned to Riverflux Audio RF-16VU**: threshold mapped to the
  reference's 0.01–3 V RMS range, compression law 1:1–30:1, centre knee now
  hard (OverEasy available above centre), release shortened to the measured
  ~100 ms, harmonics matched (H3 ≈ −67 dB, H2 ≈ −80 dB). All nine static-curve
  points land within 0.4 dB of the reference at 4:1 and 8:1.
- **2254 ballpark-tuned to IK British Channel's compressor** (the installed
  Analog Obsession BritChannel has no compressor section): threshold
  +3…−27 dBFS, effective ratio ≈ 1.7–5:1, attack 1–100 ms, release 15–270 ms,
  H2/H3/H5 within a few dB of the reference; make-up stays on the output.
- **STA** now 3.3:1, attack 25–75 ms with recovery 0.4–11 s and a long tail;
  **436** now 2:1/4:1 with fixed 50 ms attack and 0.3–1.3 s release;
  **864** now 10:1 with a slow (~2 s) release; **Twin 78** attack 20 µs–2 ms;
  **DS1** attack 0.1–50 ms. Tuning data in `tools/ref_tune.py`.
- Level trims recalibrated after tuning (all nine noon levels within 0.1 dB).

### Added

- **Track identity refresh** (from Comp Suite): the CLAP now refreshes its
  host track name/key on the main thread periodically and republishes it over
  the Suite peer bus, so Suite Control tracks moves and renames.
- The insert short name is now `XCOMP` so Suite Control can tell the two
  compressor inserts apart.

## 0.1.0 — 2026-12-25

First release: Comp Suite EXTRA, a companion plug-in to Comp Suite.

### Added

- **Nine Comp Suite EXTRA models** (circuit-informed originals, shared from
  `hearth-dsp` 0.6.0 in `include/hdsp/modules/comp/`):
  - **670** — stereo variable-mu tube limiter, six-position time constant,
    dual-mono to linked detection.
  - **160** — feed-forward RMS VCA compressor, 1:1–20:1 compression and
    hard-knee to OverEasy soft-knee.
  - **Twin 78** — two-channel feed-forward FET limiter, cleaner wide-band
    voicing, dual-mono to linked.
  - **2254** — transformer-coupled diode-bridge feedback compressor with
    switchable fast limiter section and side-chain high-pass.
  - **STA** — slow variable-mu tube leveler with two-stage program-dependent
    recovery.
  - **436** — push-pull variable-mu compressor with Compress/Limit switch and
    driven core colour.
  - **864** — broadcast variable-mu limiter with Bias control.
  - **Mini** — fast solid-state vocal limiter with Drive, Crunch and a
    drive-dependent presence lift.
  - **DS1** — feed-forward VCA compressor with optional depth-dependent auto
    release.
- **Shared primitives** in hearth-dsp: `VariMuDetector` and vari-mu gain law,
  `TransformerStage` (core roll-off plus asymmetric saturation and DC block),
  `DiodeBridgeCell`, `RmsDetector` and `PeakFollower`.
- **New faceplates** for all nine models with their own colours, knob styles
  and control layouts, plus two-row model tabs (ten Comp Suite models above,
  nine EXTRA models below).
- **27 new factory presets** covering all nine EXTRA models.
- **Noon level calibration** for the EXTRA models against the Comp Suite
  programme-level reference; neutral-signal gain checks updated for the
  EXTRA models' intentional low-end roll-off.
- **Embedded UI and LV2 metadata** updated for all nineteen models.

### Inherited from Comp Suite 1.4.1

- The original ten models (Clean, Easy, 76Blue, 76Black, 2A, 3A, Xpress, VCA,
  Molot, Red), shared ratio ladder, oversampling Off/2×/4×, global limiter
  with true peak, auto make-up, parallel mix, external side-chain, M/S modes,
  user presets, REAPER embedded strip and Suite Control insert support.
- Fixed the on-screen Toggle widget so the top position writes the widget's
  own value (e.g. the 2A LIMIT position) rather than always writing 1.

Note: these models are not emulations of, or endorsed by, any hardware
manufacturer; see the README for the circuit families they are informed by.
