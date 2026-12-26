// Comp Suite Extra — noon level calibration aid (development tool).
// Prints the raw noon output power and the trimmed level for every model on
// the same programme-like three-tone signal the DSP test uses.
#include <cmath>
#include <cstdio>
#include <vector>

#include "dsp/engine.hpp"
#include "params.hpp"

using namespace comp;

int main() {
  const float kSr = 48000.0f;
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
    sh.set(P_BEEF, 0.0);
    sh.set(P_AIR, 0.0);
    const bool extraModel = m >= static_cast<int>(Model::F670);
    if (extraModel) {
      // Zero trims for the raw level read, then print the trim suggestion.
      sh.set(P_THRESHOLD, 0.5);
      sh.set(P_KNEE, 0.5);
    }
    // Measure with trim removed so the suggestion is independent of the table.
    const float savedTrim = kModelTrimDb[m];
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
    // Engine output includes the trim; remove it to get the raw model level.
    double raw = 10.0 * std::log10(sum / count + 1e-20) - savedTrim;
    const double target = -22.3;
    std::printf("%2d %-8s raw %7.2f dB  trim %+5.1f dB  final %7.2f dB  "
                "suggested trim %+5.1f dB\n",
                m, kModelLabels[m], raw, savedTrim, raw + savedTrim,
                target - raw);
  }
  return 0;
}
