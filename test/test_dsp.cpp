// Comp Suite Extra — DSP sanity tests
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>
#include <cstdio>
#include <vector>

#include "dsp/engine.hpp"
#include "params.hpp"
#include "presets.hpp"

using namespace comp;

namespace {

int gFailures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) {
    ++gFailures;
  }
}

constexpr float kSr = 48000.0f;

// Renders a sine at the given level through the engine and returns the
// stereo output plus the peak gain reduction seen.
struct Render {
  std::vector<float> left;
  std::vector<float> right;
  float peakGr = 0.0f;
};

Render renderSine(Engine& engine, const Controls& c, float freq, float dbfs,
                  float seconds, float sampleRate = kSr) {
  engine.setControls(c);
  const int n = static_cast<int>(seconds * sampleRate);
  Render r;
  r.left.resize(n);
  r.right.resize(n);
  const float amp = dbToGain(dbfs);
  for (int i = 0; i < n; ++i) {
    const float s = amp * std::sin(2.0f * kPi * freq * i / sampleRate);
    r.left[i] = s;
    r.right[i] = s;
  }
  // Process in 256-frame blocks, as a host would.
  Meters meters;
  for (int start = 0; start < n; start += 256) {
    const int len = std::min(256, n - start);
    engine.process(r.left.data() + start, r.right.data() + start, len, meters);
    r.peakGr = std::max(r.peakGr, meters.grDb);
  }
  return r;
}

float rmsTail(const std::vector<float>& x, float seconds) {
  const int tail = static_cast<int>(seconds * kSr);
  const int start = static_cast<int>(x.size()) - tail;
  double sum = 0.0;
  for (int i = start; i < static_cast<int>(x.size()); ++i) {
    sum += static_cast<double>(x[i]) * x[i];
  }
  return static_cast<float>(std::sqrt(sum / tail));
}

// Magnitude of one frequency bin under a Hann window, for alias checks.
float toneMagnitude(const std::vector<float>& x, double hz, double sr) {
  const int n = static_cast<int>(x.size());
  double re = 0.0;
  double im = 0.0;
  for (int i = 0; i < n; ++i) {
    const double w = 0.5 - 0.5 * std::cos(2.0 * 3.141592653589793 * i / (n - 1));
    const double ph = 2.0 * 3.141592653589793 * hz * i / sr;
    re += w * x[i] * std::cos(ph);
    im -= w * x[i] * std::sin(ph);
  }
  return static_cast<float>(std::hypot(re, im) / n);
}

bool allFinite(const Render& r) {
  for (size_t i = 0; i < r.left.size(); ++i) {
    if (!std::isfinite(r.left[i]) || !std::isfinite(r.right[i])) {
      return false;
    }
  }
  return true;
}

Controls baseControls(Model model) {
  Controls c;
  c.model = static_cast<int>(model);
  c.enabled = true;
  c.input = 0.5f;
  c.threshold = 0.5f;
  c.ratio = 0.5f;
  c.attack = 0.5f;
  c.release = 0.5f;
  c.makeup = 0.5f;
  c.output = 0.5f;
  c.mix = 1.0f;
  return c;
}

} // namespace

int main() {

  // Every model stays finite and compresses a loud sine.
  for (int m = 0; m < static_cast<int>(Model::Count); ++m) {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(static_cast<Model>(m));
    const Render r = renderSine(engine, c, 100.0f, -6.0f, 1.0f);
    char label[96];
    std::snprintf(label, sizeof(label), "model %d finite output", m);
    check(allFinite(r), label);
    std::snprintf(label, sizeof(label),
                  "model %d reduces a loud sine (GR %.1f dB)", m, r.peakGr);
    check(r.peakGr > 0.5f, label);
  }

  // External side-chain: a loud side-chain must reduce a quiet main signal.
  {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(Model::F670);
    c.externalSidechain = true;
    engine.setControls(c);
    Meters meters;
    std::vector<float> l(256, 0.0f), r(256, 0.0f), sc(256, 0.0f);
    float peakGr = 0.0f;
    for (int b = 0; b < 200; ++b) {
      for (int i = 0; i < 256; ++i) {
        const float t = static_cast<float>(b * 256 + i) / kSr;
        sc[i] = 0.5f * std::sin(2.0f * kPi * 200.0f * t);
        l[i] = r[i] = 0.0f;  // main input silent
      }
      engine.process(l.data(), r.data(), 256, meters, sc.data(), sc.data());
      peakGr = std::max(peakGr, meters.grDb);
    }
    char label[128];
    std::snprintf(label, sizeof(label),
                  "external side-chain reduces a silent signal (GR %.1f dB)",
                  peakGr);
    // The feedback slope must not be applied outside the loop: with it, a
    // normal side-chain level pinned the detector at 50+ dB.
    check(peakGr > 3.0f && peakGr < 25.0f, label);
  }

  // Auto-makeup restores the level as reduction deepens.
  {
    const auto outLevel = [](bool autoMakeup) {
      Engine engine;
      engine.prepare(kSr);
      Controls c = baseControls(Model::F670);
      c.input = 0.85f;
      c.autoMakeup = autoMakeup;
      return rmsTail(renderSine(engine, c, 500.0f, -12.0f, 4.0f).left, 2.0f);
    };
    const float manual = outLevel(false);
    const float automatic = outLevel(true);
    char label[144];
    std::snprintf(label, sizeof(label),
                  "auto-makeup restores level (%.1f dB louder)",
                  gainToDb(automatic) - gainToDb(manual));
    check(gainToDb(automatic) - gainToDb(manual) > 2.0f, label);
  }

  // Switching models does not produce NaNs or runaway levels.
  {
    Engine engine;
    engine.prepare(kSr);
    Meters meters;
    std::vector<float> l(256), r(256);
    bool ok = true;
    float maxAbs = 0.0f;
    for (int round = 0; round < 60; ++round) {
      Controls c = baseControls(
          static_cast<Model>(round % static_cast<int>(Model::Count)));
      c.input = 0.7f;
      engine.setControls(c);
      for (int block = 0; block < 4; ++block) {
        for (int i = 0; i < 256; ++i) {
          l[i] = r[i] = 0.7f * std::sin(0.03f * (block * 256 + i));
        }
        engine.process(l.data(), r.data(), 256, meters);
        for (int i = 0; i < 256; ++i) {
          if (!std::isfinite(l[i])) {
            ok = false;
          }
          maxAbs = std::max(maxAbs, std::fabs(l[i]));
        }
      }
    }
    char label[96];
    std::snprintf(label, sizeof(label),
                  "model switching stays finite and bounded (peak %.1f)", maxAbs);
    check(ok && maxAbs < 8.0f, label);
  }

  // Oversampling modes: zero delay when off, exact reported latency when on,
  // and unity gain for a quiet sine in every mode.
  for (int mode = 0; mode < 3; ++mode) {
    const int expectedLatency = mode == 0 ? 0 : (mode == 1 ? 30 : 45);
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(Model::F670);
    c.threshold = 1.0f;
    c.input = 0.5f;
    c.output = 0.5f;
    c.oversample = static_cast<float>(mode);
    engine.setControls(c);
    char label[96];
    std::snprintf(label, sizeof(label),
                  "oversampling mode %d reports latency %d", mode,
                  expectedLatency);
    check(engine.latencySamples() == expectedLatency, label);

    Meters meters;
    std::vector<float> l(1024), r(1024);
    std::fill(l.begin(), l.end(), 0.0f);
    std::fill(r.begin(), r.end(), 0.0f);
    l[64] = r[64] = 1.0f;
    engine.process(l.data(), r.data(), 1024, meters);
    int arg = 0;
    float peak = 0.0f;
    for (int i = 0; i < 1024; ++i) {
      if (std::fabs(l[i]) > peak) {
        peak = std::fabs(l[i]);
        arg = i;
      }
    }
    std::snprintf(label, sizeof(label),
                  "oversampling mode %d delay is %d samples", mode,
                  arg - 64);
    // The model's colour stage shifts the impulse peak by up to a sample, so
    // allow +/-1 around the reported latency.
    check(std::abs((arg - 64) - expectedLatency) <= 1, label);

    // A -30 dBFS tone must come through at the same level.
    Engine gain;
    gain.prepare(kSr);
    gain.setControls(c);
    const Render pass = renderSine(gain, c, 1000.0f, -30.0f, 0.5f);
    const float expected = dbToGain(-30.0f) / std::sqrt(2.0f) *
                           dbToGain(kModelTrimDb[static_cast<int>(Model::F670)]);
    std::snprintf(label, sizeof(label),
                  "oversampling mode %d is unity (%.2f dB)", mode,
                  gainToDb(rmsTail(pass.left, 0.1f)) - gainToDb(expected));
    check(std::fabs(rmsTail(pass.left, 0.1f) - expected) < 0.002f, label);
  }

  // The oversampler must keep left and right completely separate.  Sharing
  // filter history made the right channel inherit the left channel's tail:
  // a buzz, louder on the right.
  for (int mode = 1; mode < 3; ++mode) {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(Model::F670);
    c.threshold = 1.0f;  // no compression
    c.input = 0.5f;
    c.output = 0.5f;
    c.oversample = static_cast<float>(mode);
    engine.setControls(c);

    const int n = 4096;
    std::vector<float> l(n), r(n);
    Meters meters;
    for (int i = 0; i < n; ++i) {
      l[i] = 0.2f * std::sin(2.0f * kPi * 1000.0f * i / kSr);
      r[i] = 0.0f;
    }
    for (int start = 0; start < n; start += 256) {
      engine.process(l.data() + start, r.data() + start,
                     std::min(256, n - start), meters);
    }
    double leftPower = 0.0;
    double rightPower = 0.0;
    for (int i = n / 2; i < n; ++i) {
      leftPower += static_cast<double>(l[i]) * l[i];
      rightPower += static_cast<double>(r[i]) * r[i];
    }
    char label[128];
    std::snprintf(label, sizeof(label),
                  "oversampling mode %d keeps L and R separate (R %.1f dB)",
                  mode, 10.0 * std::log10((rightPower + 1e-30) /
                                          (leftPower + 1e-30)));
    check(leftPower > 1.0 && rightPower < 1.0e-10, label);

    // A right-only signal must not leak into the left either.
    engine.reset();
    for (int i = 0; i < n; ++i) {
      l[i] = 0.0f;
      r[i] = 0.2f * std::sin(2.0f * kPi * 1000.0f * i / kSr);
    }
    for (int start = 0; start < n; start += 256) {
      engine.process(l.data() + start, r.data() + start,
                     std::min(256, n - start), meters);
    }
    double l2 = 0.0;
    double r2 = 0.0;
    for (int i = n / 2; i < n; ++i) {
      l2 += static_cast<double>(l[i]) * l[i];
      r2 += static_cast<double>(r[i]) * r[i];
    }
    std::snprintf(label, sizeof(label),
                  "oversampling mode %d keeps R out of L (L %.1f dB)", mode,
                  10.0 * std::log10((l2 + 1e-30) / (r2 + 1e-30)));
    check(r2 > 1.0 && l2 < 1.0e-10, label);
  }

  // A non-finite or absurd input sample must not poison the model state.
  for (int m = 0; m < static_cast<int>(Model::Count); ++m) {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(static_cast<Model>(m));
    c.input = 0.9f;
    c.threshold = 0.2f;
    engine.setControls(c);
    Meters meters;
    std::vector<float> l(256), r(256);
    for (int i = 0; i < 256; ++i) {
      l[i] = (i % 3 == 0) ? std::nanf("") : ((i % 3 == 1) ? INFINITY : 1.0e30f);
      r[i] = -l[i];
    }
    engine.process(l.data(), r.data(), 256, meters);
    bool ok = std::isfinite(meters.grDb) && std::isfinite(meters.outPeakDb);
    // Then normal audio must still come through cleanly.
    for (int block = 0; block < 20; ++block) {
      for (int i = 0; i < 256; ++i) {
        const float t = static_cast<float>(block * 256 + i) / kSr;
        l[i] = r[i] = 0.3f * std::sin(2.0f * kPi * 220.0f * t);
      }
      engine.process(l.data(), r.data(), 256, meters);
      for (int i = 0; i < 256; ++i) {
        if (!std::isfinite(l[i]) || !std::isfinite(r[i])) {
          ok = false;
        }
      }
    }
    char label[96];
    std::snprintf(label, sizeof(label),
                  "model %d survives non-finite input", m);
    check(ok, label);
  }

  // With neutral settings and a quiet mid-band signal, every model passes
  // audio at its calibration trim: no model adds gain or colour of its own.
  for (int m = 0; m < static_cast<int>(Model::Count); ++m) {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(static_cast<Model>(m));
    c.input = 0.5f;      // EXTRA models centre input on unity
    c.threshold = 1.0f;  // no reduction
    c.makeup = 0.5f;     // unity: the make-up controls are bipolar
    c.output = 0.5f;
    c.ratio = 0.5f;
    c.knee = 0.5f;
    c.satDrive = 0.5f;
    c.distortion = 0.0f;
    c.link = 1.0f;
    const Render r = renderSine(engine, c, 500.0f, -30.0f, 0.5f);
    const float inRms = dbToGain(-30.0f) / std::sqrt(2.0f);
    const float outDb = gainToDb(rmsTail(r.left, 0.1f)) - gainToDb(inRms);
    const float expectedDb = kModelTrimDb[m];
    char label[96];
    std::snprintf(label, sizeof(label), "model %d neutral is unity (%.2f dB)",
                  m, outDb);
    check(std::fabs(outDb - expectedDb) < 0.5f, label);
  }

  // At noon, every model must land at roughly the same output level, so a
  // user can flip tabs and choose by sound rather than by loudness.
  {
    std::vector<float> level((size_t)Model::Count, 0.0f);
    for (int m = 0; m < static_cast<int>(Model::Count); ++m) {
      Shared sh;
      sh.set(P_MODEL, m);
      sh.set(P_INPUT, 0.5);
      sh.set(P_OUTPUT, 0.5);
      sh.set(P_MAKEUP, 0.5);
      sh.set(P_ATTACK, 0.5);
      sh.set(P_RELEASE, 0.5);
      sh.set(P_RATIO, 3);
      sh.set(P_THRESHOLD, 0.5);
      sh.set(P_KNEE, 0.5);
      sh.set(P_MIX, 1.0);
      sh.set(P_DISTORTION, 0.0);
      sh.set(P_SAT_DRIVE, 0.5);
      Engine engine;
      engine.prepare(kSr);
      engine.setControls(controlsFrom(sh));
      Meters meters;
      std::vector<float> l(256), r(256);
      double sum = 0.0;
      int count = 0;
      for (int b = 0; b < 160; ++b) {
        for (int i = 0; i < 256; ++i) {
          const float t = static_cast<float>(b * 256 + i) / kSr;
          l[i] = r[i] =
              0.07f * (std::sin(2.0f * kPi * 100.0f * t) +
                       std::sin(2.0f * kPi * 1000.0f * t) +
                       std::sin(2.0f * kPi * 8000.0f * t));
        }
        engine.process(l.data(), r.data(), 256, meters);
        if (b > 80) {
          for (int i = 0; i < 256; ++i) {
            sum += static_cast<double>(l[i]) * l[i] +
                   static_cast<double>(r[i]) * r[i];
            count += 2;
          }
        }
      }
      level[m] = static_cast<float>(
          10.0 * std::log10(sum / count + 1.0e-20));  // power dB
    }
    float lo = level[0];
    float hi = level[0];
    for (float v : level) {
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
    char label[128];
    std::snprintf(label, sizeof(label),
                  "models are level-matched at noon (spread %.1f dB)", hi - lo);
    check(hi - lo < 3.5f, label);
  }

  // Moving the input knob must not produce zipper clicks: the gain is
  // smoothed, so no sample step should exceed the signal's own slope by much.
  {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(Model::F670);
    Meters meters;
    std::vector<float> l(256), r(256);
    float maxStep = 0.0f;
    float prev = 0.0f;
    bool first = true;
    for (int block = 0; block < 80; ++block) {
      c.input = block < 20 ? 0.30f : (block < 25 ? 0.85f : 0.55f);
      engine.setControls(c);
      for (int i = 0; i < 256; ++i) {
        const float t = static_cast<float>((block * 256 + i)) / kSr;
        l[i] = r[i] = 0.2f * std::sin(2.0f * kPi * 220.0f * t);
      }
      engine.process(l.data(), r.data(), 256, meters);
      for (int i = 0; i < 256; ++i) {
        if (!first) {
          maxStep = std::max(maxStep, std::fabs(l[i] - prev));
        }
        prev = l[i];
        first = false;
      }
    }
    char label[96];
    std::snprintf(label, sizeof(label), "input knob moves without clicks (max step %.3f)", maxStep);
    check(maxStep < 0.25f, label);
  }

  // A low-frequency transient must not leave a DC offset behind (the "fart"
  // from asymmetric saturation).
  {
    Engine engine;
    engine.prepare(kSr);
    Controls c = baseControls(Model::A436);
    c.input = 0.75f;
    engine.setControls(c);
    Meters meters;
    std::vector<float> l(256), r(256);
    std::vector<float> out;
    for (int block = 0; block < 100; ++block) {
      for (int i = 0; i < 256; ++i) {
        const int n = block * 256 + i;
        const float env = std::exp(-static_cast<float>(n) / (0.12f * kSr));
        l[i] = r[i] = 0.8f * env * std::sin(2.0f * kPi * 55.0f * n / kSr);
      }
      engine.process(l.data(), r.data(), 256, meters);
      out.insert(out.end(), l.begin(), l.end());
    }
    double sum = 0.0;
    // Five whole 55 Hz cycles in the fully decayed tail: the mean is DC, not
    // an artefact of a partial cycle.
    const size_t tail = static_cast<size_t>(5.0f * kSr / 55.0f);
    for (size_t i = out.size() - tail; i < out.size(); ++i) sum += out[i];
    const double dc = sum / static_cast<double>(tail);
    char label[96];
    std::snprintf(label, sizeof(label), "kick leaves no DC offset (%.4f)", dc);
    check(std::fabs(dc) < 0.01, label);
  }

  // Every factory preset must apply cleanly and produce finite audio.
  {
    check(comp::kPresetCount >= 20, "at least 20 factory presets");
    bool everyPresetOk = true;
    for (int i = 0; i < comp::kPresetCount; ++i) {
      comp::Shared shared;
      const comp::Preset& p = comp::kPresets[i];
      shared.set(comp::P_MODEL, p.model);
      for (const comp::PresetValue& v : p.values) {
        if (v.param >= 0) {
          shared.set(static_cast<uint32_t>(v.param), v.value);
        }
      }
      Engine engine;
      engine.prepare(kSr);
      Controls c = comp::controlsFrom(shared);
      const Render r = renderSine(engine, c, 120.0f, -12.0f, 0.3f);
      if (!allFinite(r)) {
        everyPresetOk = false;
      }
    }
    check(everyPresetOk, "factory presets render finite audio");
  }

  // Parameters from a host must never poison the engine.
  {
    Shared sh;
    sh.set(P_INPUT, 0.5);
    sh.set(P_INPUT, std::nan(""));
    check(sh.get(P_INPUT) == 0.5, "NaN parameter is ignored");
    sh.setFromHost(P_INPUT, std::nan(""));
    check(sh.get(P_INPUT) == 0.5, "NaN from host is ignored");
    sh.set(P_INPUT, 1e30);
    check(sh.get(P_INPUT) == 1.0, "huge parameter clamps to range");
    sh.set(P_RATIO, 5.4);
    check(sh.get(P_RATIO) == 5.0, "stepped parameter rounds");
    sh.setFromHost(P_RATIO, 5.6);
    check(sh.get(P_RATIO) == 6.0, "stepped host parameter rounds");
    sh.setFromHost(P_MODEL, 3.4);
    check(sh.get(P_MODEL) == 3.0, "model value from host rounds");
    sh.set(P_MODEL, -7.0);
    check(sh.get(P_MODEL) == 0.0, "negative parameter clamps");
  }

  std::printf("%d failure(s)\n", gFailures);
  return gFailures == 0 ? 0 : 1;
}
