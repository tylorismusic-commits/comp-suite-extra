// Comp Suite Extra — controls.hpp
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>

namespace comp {

// Model selector, in the order shown on the style tabs.  Comp Suite Extra
// carries only the nine EXTRA models; the ten Comp Suite classics stay in
// Comp Suite itself.
enum class Model : int {
  F670 = 0,    // stereo variable-mu tube limiter (Fairchild 670 family)
  D160 = 1,    // feed-forward RMS VCA compressor (dbx 160 family)
  Twin78 = 2,  // two-channel FET limiter (Urei 1178 family)
  N2254 = 3,   // diode-bridge transformer compressor (Neve 2254 family)
  Sta = 4,     // slow vari-mu tube leveler (Gates STA-Level family)
  A436 = 5,    // push-pull vari-mu tube compressor (Altec 436 family)
  F864 = 6,    // broadcast vari-mu limiter (Federal AM864U family)
  Mini = 7,    // solid-state vocal limiter (A&H Mini Limiter family)
  Ds1 = 8,     // feed-forward VCA compressor (Drawmer DS-1 family)
  Count = 9
};

// Output calibration so the models sit at roughly the same level when the
// controls are in the same place.  Measured at noon settings on
// programme-like material (see tools/calibrate.cpp) and matched to the
// Comp Suite reference level.  The output knob is a trim around this
// calibrated level and does not change the dynamics.
inline constexpr float kModelTrimDb[static_cast<std::size_t>(
    Model::Count)] = {
    -0.3f,  // F670 (tuned to T-RackS VC-670)
    6.7f,   // D160 (tuned to RF-16VU)
    -0.5f,  // Twin78
    -0.1f,  // N2254 (tuned to T-RackS British Channel)
    -0.1f,  // Sta
    -0.1f,  // A436
    0.8f,   // F864
    1.6f,   // Mini
    3.0f,   // Ds1
};

// Every control is normalised to 0..1.  Each model maps the shared slots to
// its own physical controls, so the UI only shows the ones a model has.
struct Controls {
  int model = 0;
  bool enabled = true;      // power / compress on
  float input = 0.5f;       // Input drive (670, Twin 78, STA, 436, 864, Mini)
  float threshold = 0.5f;   // 670, 160, 2254, DS1
  float ratio = 0.5f;       // 160: compression 0..8; Twin 78/2254/DS1 ladder; 436: Compress/Limit
  float attack = 0.5f;      // Twin 78, 2254, DS1
  float release = 0.5f;     // 670: six-position time constant; others recovery
  float makeup = 0.5f;      // 2254 only
  float output = 0.5f;      // output trim, 0.5 = unity
  float mix = 1.0f;         // parallel blend, applied once by the engine
  float sidechainHpf = 0.0f;  // 2254 only
  float distortion = 0.0f;  // 2254: limiter section toggle (0 off, 1 on)
  bool limiterOn = false;   // output limiter
  float limitThreshold = 0.5f;
  bool autoMakeup = false;  // track average reduction and restore the level
  bool externalSidechain = false;  // detect from the side-chain inputs
  bool truePeak = false;           // limiter detects inter-sample peaks
  float link = 1.0f;               // 670 / Twin 78: 0 dual mono, 1 linked
  bool vcaAutoRelease = false;     // DS1: depth-dependent auto release
  float knee = 0.5f;               // 160: OverEasy knee; 864: Bias
  float satDrive = 0.5f;           // Mini: Crunch
  float oversample = 0.0f;         // 0 Off, 1 2x, 2 4x
  int msMode = 0;                  // 0 stereo, 1 M/S, 2 mid, 3 side
};

// Metering published by the engine, in dB or normalised units.
struct Meters {
  float grDb = 0.0f;        // gain reduction, positive dB
  float outPeakDb = -120.0f;  // louder of the two output channels
  float outVuDb = -120.0f;    // averaged output for the VU needle
  float inPeakDb = -120.0f;   // louder of the two input channels
  // Per-channel levels, for stereo meters.
  float outPeakLDb = -120.0f;
  float outPeakRDb = -120.0f;
  float inPeakLDb = -120.0f;
  float inPeakRDb = -120.0f;
  // Detector source, for the transfer display: the side-chain input when the
  // host routed one and External is selected.
  float scPeakDb = -120.0f;
  bool scActive = false;
};

} // namespace comp
