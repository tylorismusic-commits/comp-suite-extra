// Comp Suite Extra — factory presets
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "params.hpp"

namespace comp {

// A preset sets the parameters it cares about; -1 means "leave as is".
struct PresetValue {
  // Defaults make unused slots inert.  Without this, zero-filled entries read
  // as {param 0, value 0} - and parameter 0 is Model, so applying a preset
  // reset the compressor back to the first model.
  int16_t param = -1;
  float value = 0.0f;
};

struct Preset {
  const char* name;
  const char* category;
  int model;
  PresetValue values[P_COUNT + 1];
};

// Three starting points per model: the way each unit tends to turn up in a
// session (vocal, drums/bass, mix bus or parallel).
inline constexpr Preset kPresets[] = {
    // --- 670 ----------------------------------------------------------------
    {"670 Vocal Glue", "Vocals", 0,
     {{P_INPUT, 0.50f}, {P_THRESHOLD, 0.45f}, {P_RELEASE, 0.40f},
      {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.55f}, {P_MIX, 1.f}, {-1, 0}}},
    {"670 Drum Room", "Drums", 0,
     {{P_INPUT, 0.62f}, {P_THRESHOLD, 0.35f}, {P_RELEASE, 0.20f},
      {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.48f}, {P_MIX, 1.f}, {-1, 0}}},
    {"670 Mix Bus", "Mix Bus", 0,
     {{P_INPUT, 0.48f}, {P_THRESHOLD, 0.55f}, {P_RELEASE, 0.40f},
      {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.52f}, {P_MIX, 1.f}, {-1, 0}}},
    // --- 160 ----------------------------------------------------------------
    {"160 Vocal Level", "Vocals", 1,
     {{P_THRESHOLD, 0.55f}, {P_RATIO, 4.f}, {P_KNEE, 0.70f},
      {P_OUTPUT, 0.56f}, {P_MIX, 1.f}, {-1, 0}}},
    {"160 Bass Control", "Bass", 1,
     {{P_THRESHOLD, 0.45f}, {P_RATIO, 5.f}, {P_KNEE, 0.30f},
      {P_OUTPUT, 0.54f}, {P_MIX, 1.f}, {-1, 0}}},
    {"160 Drum Bus", "Drums", 1,
     {{P_THRESHOLD, 0.40f}, {P_RATIO, 5.f}, {P_KNEE, 0.50f},
      {P_OUTPUT, 0.50f}, {P_MIX, 1.f}, {-1, 0}}},
    // --- Twin 78 ------------------------------------------------------------
    {"Twin 78 Vocal Clean", "Vocals", 2,
     {{P_INPUT, 0.52f}, {P_RATIO, 3.f}, {P_ATTACK, 0.25f},
      {P_RELEASE, 0.45f}, {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.52f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"Twin 78 Drum Smash", "Drums", 2,
     {{P_INPUT, 0.72f}, {P_RATIO, 7.f}, {P_ATTACK, 0.70f},
      {P_RELEASE, 0.30f}, {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.45f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"Twin 78 Bass Control", "Bass", 2,
     {{P_INPUT, 0.58f}, {P_RATIO, 4.f}, {P_ATTACK, 0.40f},
      {P_RELEASE, 0.50f}, {P_VCA_LINK, 1.0f}, {P_OUTPUT, 0.52f},
      {P_MIX, 1.f}, {-1, 0}}},
    // --- 2254 ---------------------------------------------------------------
    {"2254 Vocal Silk", "Vocals", 3,
     {{P_THRESHOLD, 0.50f}, {P_RATIO, 3.f}, {P_ATTACK, 0.45f},
      {P_RELEASE, 0.45f}, {P_MAKEUP, 0.55f}, {P_SC_HPF, 0.55f},
      {P_DISTORTION, 0.f}, {P_MIX, 1.f}, {-1, 0}}},
    {"2254 Drum Punch", "Drums", 3,
     {{P_THRESHOLD, 0.42f}, {P_RATIO, 5.f}, {P_ATTACK, 0.25f},
      {P_RELEASE, 0.40f}, {P_MAKEUP, 0.52f}, {P_SC_HPF, 0.45f},
      {P_DISTORTION, 1.f}, {P_MIX, 1.f}, {-1, 0}}},
    {"2254 Mix Glue", "Mix Bus", 3,
     {{P_THRESHOLD, 0.58f}, {P_RATIO, 2.f}, {P_ATTACK, 0.60f},
      {P_RELEASE, 0.55f}, {P_MAKEUP, 0.54f}, {P_SC_HPF, 0.50f},
      {P_DISTORTION, 0.f}, {P_MIX, 1.f}, {-1, 0}}},
    // --- STA ----------------------------------------------------------------
    {"STA Vocal Warmth", "Vocals", 4,
     {{P_INPUT, 0.55f}, {P_RELEASE, 0.50f}, {P_OUTPUT, 0.55f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"STA Bass Glue", "Bass", 4,
     {{P_INPUT, 0.62f}, {P_RELEASE, 0.65f}, {P_OUTPUT, 0.52f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"STA Room Level", "Drums", 4,
     {{P_INPUT, 0.50f}, {P_RELEASE, 0.35f}, {P_OUTPUT, 0.56f},
      {P_MIX, 1.f}, {-1, 0}}},
    // --- 436 ----------------------------------------------------------------
    {"436 Vocal Thick", "Vocals", 5,
     {{P_INPUT, 0.56f}, {P_RELEASE, 0.45f}, {P_RATIO, 0.f},
      {P_OUTPUT, 0.55f}, {P_MIX, 1.f}, {-1, 0}}},
    {"436 Drum Room", "Drums", 5,
     {{P_INPUT, 0.68f}, {P_RELEASE, 0.35f}, {P_RATIO, 1.f},
      {P_OUTPUT, 0.50f}, {P_MIX, 1.f}, {-1, 0}}},
    {"436 Bass Push", "Bass", 5,
     {{P_INPUT, 0.62f}, {P_RELEASE, 0.55f}, {P_RATIO, 0.f},
      {P_OUTPUT, 0.52f}, {P_MIX, 1.f}, {-1, 0}}},
    // --- 864 ----------------------------------------------------------------
    {"864 Broadcast Vocal", "Vocals", 6,
     {{P_INPUT, 0.55f}, {P_KNEE, 0.60f}, {P_OUTPUT, 0.55f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"864 Clean Peak Stop", "Mix Bus", 6,
     {{P_INPUT, 0.45f}, {P_KNEE, 0.80f}, {P_OUTPUT, 0.54f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"864 Gritty Drums", "Drums", 6,
     {{P_INPUT, 0.68f}, {P_KNEE, 0.30f}, {P_OUTPUT, 0.48f},
      {P_MIX, 1.f}, {-1, 0}}},
    // --- Mini ---------------------------------------------------------------
    {"Mini Collins Vocal", "Vocals", 7,
     {{P_INPUT, 0.60f}, {P_SAT_DRIVE, 0.60f}, {P_OUTPUT, 0.56f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"Mini Vocal Crunch", "Vocals", 7,
     {{P_INPUT, 0.70f}, {P_SAT_DRIVE, 0.80f}, {P_OUTPUT, 0.50f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"Mini Parallel Vocal", "Parallel", 7,
     {{P_INPUT, 0.72f}, {P_SAT_DRIVE, 0.70f}, {P_OUTPUT, 0.45f},
      {P_MIX, 0.40f}, {-1, 0}}},
    // --- DS1 ----------------------------------------------------------------
    {"DS1 Vocal Control", "Vocals", 8,
     {{P_THRESHOLD, 0.52f}, {P_RATIO, 3.f}, {P_ATTACK, 0.35f},
      {P_RELEASE, 0.45f}, {P_VCA_AUTO, 1.f}, {P_OUTPUT, 0.54f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"DS1 Drum Bus", "Drums", 8,
     {{P_THRESHOLD, 0.45f}, {P_RATIO, 4.f}, {P_ATTACK, 0.70f},
      {P_RELEASE, 0.30f}, {P_VCA_AUTO, 0.f}, {P_OUTPUT, 0.52f},
      {P_MIX, 1.f}, {-1, 0}}},
    {"DS1 Bass Level", "Bass", 8,
     {{P_THRESHOLD, 0.48f}, {P_RATIO, 3.f}, {P_ATTACK, 0.45f},
      {P_RELEASE, 0.50f}, {P_VCA_AUTO, 1.f}, {P_OUTPUT, 0.53f},
      {P_MIX, 1.f}, {-1, 0}}},
};

inline constexpr int kPresetCount =
    static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));

} // namespace comp
