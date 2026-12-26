// Comp Suite Extra — typed parameter values
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <hdsp/hdsp.hpp>

#include "params.hpp"

namespace comp {

inline std::string lowerText(std::string s) {
  for (char& c : s) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return s;
}

inline std::string trimText(const std::string& s) {
  const size_t a = s.find_first_not_of(" \t");
  if (a == std::string::npos) {
    return {};
  }
  const size_t b = s.find_last_not_of(" \t");
  return s.substr(a, b - a + 1);
}

// --- Per-model ranges (must match the model headers in hearth-dsp) ---------

inline bool modelUsesInput(int model) {
  return model == 0 || model == 2 || (model >= 4 && model <= 7);
}
inline double inputDb(int model, double v) {
  if (model == 0) return 20.0 * v - 10.0;  // 670: -10..+10 dB
  return 36.0 * (v - 0.5);
}
inline double inputValue(int model, double db) {
  if (model == 0) return (db + 10.0) / 20.0;
  return db / 36.0 + 0.5;
}
inline bool modelUsesThreshold(int model) {
  return model == 0 || model == 1 || model == 3 || model == 8;
}
// 670 threshold is the hardware-style 0..10 sensitivity scale (higher = more
// compression); 160 maps the RF-16VU's 0.01-3 V RMS threshold; 2254 maps the
// British Channel's +10..-20 dB scale; DS1 is dBFS.
inline double thresholdDb(int model, double v) {
  if (model == 0) return 10.0 * v;
  if (model == 1) return -52.6 + 49.5 * v;
  if (model == 3) return 3.3 - 30.0 * v;
  return -40.0 + 40.0 * v;
}
inline double thresholdValue(int model, double db) {
  if (model == 0) return db / 10.0;
  if (model == 1) return (db + 52.6) / 49.5;
  if (model == 3) return (3.3 - db) / 30.0;
  return (db + 40.0) / 40.0;
}
// 160 compression law: 1:1 to 30:1 across the shared ratio ladder steps.
inline constexpr double kComp160[9] = {1.0, 1.7, 2.2, 2.9, 3.9,
                                       5.1, 6.8, 11.0, 30.0};
inline double ratio160(double knob8) {
  const double c = std::clamp(knob8, 0.0, 8.0);
  const int i = std::min(static_cast<int>(c), 7);
  const double f = c - i;
  return kComp160[i] + (kComp160[i + 1] - kComp160[i]) * f;
}
inline double ratio160Knob(double ratio) {
  int best = 0;
  double delta = 1.0e9;
  for (int i = 0; i < 9; ++i) {
    const double d = std::fabs(kComp160[i] - ratio);
    if (d < delta) {
      delta = d;
      best = i;
    }
  }
  return static_cast<double>(best);
}
inline bool modelUsesAttack(int model) {
  return model == 2 || model == 3 || model == 8;
}
inline bool modelUsesRelease(int model) {
  return model == 0 || model == 2 || model == 3 || model == 4 || model == 5 ||
         model == 8;
}
inline bool modelUsesLadderRatio(int model) {
  return model == 2 || model == 3 || model == 8;
}
inline double attackMs(int model, double v) {
  if (model == 2) return 0.02 * std::pow(100.0, v);
  if (model == 3) return 1.0 * std::pow(100.0, v);
  return 0.1 * std::pow(500.0, v);
}
inline double releaseMs(int model, double v) {
  switch (model) {
    case 2: return 50.0 * std::pow(40.0, v);
    case 3: return 15.0 * std::pow(18.0, v);
    case 4: return 400.0 * std::pow(27.5, v);
    case 5: return 300.0 * std::pow(4.333, v);
    default: return 50.0 * std::pow(40.0, v);
  }
}
// 670 six-position time-constant switch (release ms per position).
inline constexpr double kTime670Ms[6] = {300.0,  800.0,  2000.0,
                                         5000.0, 10000.0, 20000.0};

inline std::string formatParamValue(const Shared& shared, uint32_t id,
                                   double value) {
  const ParamSpec& s = kParamSpecs[id];
  const int model = static_cast<int>(shared.get(P_MODEL) + 0.5);
  if (s.labels.count > 0) {
    const int i = std::clamp(
        static_cast<int>(std::lround(value - s.min)), 0, s.labels.count - 1);
    return s.labels.names[i];
  }
  char buf[64];
  switch (id) {
    case P_ENABLED:
    case P_LIMITER_ON:
    case P_AUTO_MAKEUP:
    case P_TRUE_PEAK:
    case P_VCA_AUTO:
      return value > 0.5 ? "On" : "Off";
    case P_INPUT:
      if (modelUsesInput(model)) {
        std::snprintf(buf, sizeof(buf), "%+.1f dB", inputDb(model, value));
      } else {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      }
      return buf;
    case P_THRESHOLD:
      if (model == 0) {
        std::snprintf(buf, sizeof(buf), "%.1f", thresholdDb(model, value));
      } else if (modelUsesThreshold(model)) {
        std::snprintf(buf, sizeof(buf), "%+.1f dB",
                      thresholdDb(model, value));
      } else {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      }
      return buf;
    case P_RATIO: {
      const int step = hdsp::ratioStepFrom(static_cast<float>(value));
      if (model == 1) {
        std::snprintf(buf, sizeof(buf), "%.1f:1", ratio160(value));
      } else if (model == 5) {
        return value >= 0.5 ? "Limit" : "Compress";
      } else if (model == 4 || model == 6 || model == 7) {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      } else {
        std::snprintf(buf, sizeof(buf), "%.1f:1", hdsp::ratioFromStep(step));
      }
      return buf;
    }
    case P_ATTACK:
      if (modelUsesAttack(model)) {
        const double ms = attackMs(model, value);
        if (ms < 1.0) {
          std::snprintf(buf, sizeof(buf), "%.0f us", ms * 1000.0);
        } else {
          std::snprintf(buf, sizeof(buf), "%.0f ms", ms);
        }
      } else {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      }
      return buf;
    case P_RELEASE: {
      if (model == 0) {
        const int pos = std::clamp(
            static_cast<int>(std::lround(value * 5.0)), 0, 5);
        const double ms = kTime670Ms[pos];
        std::snprintf(buf, sizeof(buf), "%.2g s", ms / 1000.0);
        return buf;
      }
      if (modelUsesRelease(model)) {
        const double ms = releaseMs(model, value);
        std::snprintf(buf, sizeof(buf), ms < 1000.0 ? "%.0f ms" : "%.2f s",
                      ms < 1000.0 ? ms : ms / 1000.0);
      } else {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      }
      return buf;
    }
    case P_MAKEUP:
      if (model == 3) {
        std::snprintf(buf, sizeof(buf), "%+.1f dB", -12.0 + 24.0 * value);
      } else {
        std::snprintf(buf, sizeof(buf), "%+.1f dB", (value - 0.5) * 20.0);
      }
      return buf;
    case P_OUTPUT:
      if (model == 0) {
        std::snprintf(buf, sizeof(buf), "%+.1f dB", 30.0 * (value - 0.5));
      } else {
        std::snprintf(buf, sizeof(buf), "%+.1f dB", -12.0 + 24.0 * value);
      }
      return buf;
    case P_MIX:
      std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      return buf;
    case P_SC_HPF:
      if (value < 0.01) {
        return "Off";
      }
      std::snprintf(buf, sizeof(buf), "%.0f Hz", 20.0 * std::pow(20.0, value));
      return buf;
    case P_KNEE:
      if (model == 1) {
        std::snprintf(buf, sizeof(buf), "%.1f dB",
                      12.0 * std::max(value - 0.5, 0.0));
      } else {
        std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      }
      return buf;
    case P_SAT_DRIVE:
      std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      return buf;
    case P_VCA_LINK:
      std::snprintf(buf, sizeof(buf), "%.0f%%", value * 100.0);
      return buf;
    case P_LIMITER_THRESH:
      std::snprintf(buf, sizeof(buf), "%.1f dB", -24.0 + 24.0 * value);
      return buf;
    default:
      std::snprintf(buf, sizeof(buf), "%.2f", value);
      return buf;
  }
}

// Text shown in the editor's value bubble.
inline std::string formatEditValue(const Shared& shared, uint32_t id,
                                   double value) {
  return formatParamValue(shared, id, value);
}

inline bool parseParamValue(const Shared& shared, uint32_t id,
                            const std::string& raw, double* out) {
  const ParamSpec& s = kParamSpecs[id];
  const int model = static_cast<int>(shared.get(P_MODEL) + 0.5);
  const std::string text = lowerText(trimText(raw));
  if (text.empty()) {
    return false;
  }
  for (int i = 0; i < s.labels.count; ++i) {
    if (text == lowerText(s.labels.names[i])) {
      *out = s.min + i;
      return true;
    }
  }
  if (text == "on" || text == "true" || text == "yes") {
    *out = 1.0;
    return true;
  }
  if (text == "off" || text == "false" || text == "no") {
    *out = 0.0;
    return true;
  }
  if (id == P_RATIO) {
    if (text == "limit") {
      *out = 1.0;
      return true;
    }
    if (text == "compress") {
      *out = 0.0;
      return true;
    }
  }

  char* end = nullptr;
  const double value = std::strtod(text.c_str(), &end);
  if (end == text.c_str()) {
    return false;
  }
  const std::string suffix = trimText(std::string(end));
  auto ms = [&]() {
    if (suffix == "us" || suffix == "\u00b5s") {
      return value / 1000.0;
    }
    return suffix == "s" || suffix == "sec" ? value * 1000.0 : value;
  };
  auto hz = [&]() {
    return suffix == "khz" || suffix == "k" ? value * 1000.0 : value;
  };
  auto percent = [&]() {
    return suffix == "%" || value > 1.0 ? value / 100.0 : value;
  };
  auto clamp01 = [](double v) { return std::clamp(v, 0.0, 1.0); };

  switch (id) {
    case P_RATIO: {
      if (model == 1) {
        *out = ratio160Knob(value);
        return true;
      }
      if (model == 5) {
        *out = value >= 2.0 ? 1.0 : 0.0;
        return true;
      }
      int best = 0;
      double delta = 1.0e9;
      for (int i = 0; i < 9; ++i) {
        const double d = std::fabs(hdsp::ratioFromStep(i) - value);
        if (d < delta) {
          delta = d;
          best = i;
        }
      }
      *out = best;
      return true;
    }
    case P_INPUT:
      *out = modelUsesInput(model) ? inputValue(model, value) : percent();
      return true;
    case P_THRESHOLD:
      *out = modelUsesThreshold(model) ? thresholdValue(model, value)
                                       : percent();
      return true;
    case P_ATTACK: {
      if (model == 2) {
        *out = std::log(std::max(ms(), 0.001) / 0.02) / std::log(100.0);
      } else if (model == 3) {
        *out = std::log(std::max(ms(), 0.001) / 1.0) / std::log(100.0);
      } else if (model == 8) {
        *out = std::log(std::max(ms(), 0.001) / 0.1) / std::log(500.0);
      } else {
        *out = percent();
      }
      return true;
    }
    case P_RELEASE: {
      if (model == 0) {
        if (suffix.empty() && value >= 1.0 && value <= 6.0 &&
            std::fabs(value - std::round(value)) < 1.0e-6) {
          *out = (std::round(value) - 1.0) / 5.0;
          return true;
        }
        int best = 0;
        double delta = 1.0e18;
        for (int i = 0; i < 6; ++i) {
          const double d = std::fabs(kTime670Ms[i] - ms());
          if (d < delta) {
            delta = d;
            best = i;
          }
        }
        *out = best / 5.0;
      } else if (model == 2 || model == 8) {
        *out = std::log(std::max(ms(), 0.01) / 50.0) / std::log(40.0);
      } else if (model == 3) {
        *out = std::log(std::max(ms(), 0.1) / 15.0) / std::log(18.0);
      } else if (model == 4) {
        *out = std::log(std::max(ms(), 0.1) / 400.0) / std::log(27.5);
      } else if (model == 5) {
        *out = std::log(std::max(ms(), 0.1) / 300.0) / std::log(4.333);
      } else {
        *out = percent();
      }
      return true;
    }
    case P_MAKEUP:
      *out = model == 3 ? (value + 12.0) / 24.0 : value / 20.0 + 0.5;
      return true;
    case P_OUTPUT:
      *out = model == 0 ? value / 30.0 + 0.5 : (value + 12.0) / 24.0;
      return true;
    case P_MIX:
    case P_VCA_LINK:
      *out = percent();
      return true;
    case P_SC_HPF:
      if (text == "off") {
        *out = 0.0;
      } else {
        *out = std::log(std::max(hz(), 20.0) / 20.0) / std::log(20.0);
      }
      return true;
    case P_KNEE:
      *out = model == 1 ? std::clamp(0.5 + value / 12.0, 0.0, 1.0)
                        : percent();
      return true;
    case P_SAT_DRIVE:
      *out = percent();
      return true;
    case P_LIMITER_THRESH:
      *out = (value + 24.0) / 24.0;
      return true;
    default:
      *out = value;
      return true;
  }
}

} // namespace comp
