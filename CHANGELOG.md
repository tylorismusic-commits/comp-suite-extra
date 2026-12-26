# Changelog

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
