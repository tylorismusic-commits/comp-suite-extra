// Comp Suite Extra — panel interaction tests (no X server needed).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cairo.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "params.hpp"
#include "presets.hpp"
#include "ui/panel.hpp"
#include "value_text.hpp"

using namespace comp;

namespace {
int gFailures = 0;
void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) {
    ++gFailures;
  }
}
} // namespace

int main() {
  {
    // A preset must switch the compressor model, not just the controls.
    Shared shared;
    shared.set(P_MODEL, 5);  // 436
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);

    // Click the "next preset" arrow: from Init it applies the first preset,
    // which is a 670 (model 0).
    panel.pointerDown(shared, state, 72 + 330 - 18, 32, false);
    panel.pointerUp();

    char label[128];
    std::snprintf(label, sizeof(label),
                  "preset switches model (expected 0, got %.0f)", shared.get(P_MODEL));
    check(shared.get(P_MODEL) == 0.0, label);
    check(state.presetIndex == 0, "preset index is set");

    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // The header's oversampling control cycles Off -> 2x -> 4x -> Off.
    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);
    check(shared.get(P_OVERSAMPLE) == 0.0, "oversampling starts off");
    panel.pointerDown(shared, state, 686, 32, false);
    panel.pointerUp();
    check(shared.get(P_OVERSAMPLE) == 1.0, "oversampling cycles to 2x");
    panel.pointerDown(shared, state, 686, 32, false);
    panel.pointerUp();
    check(shared.get(P_OVERSAMPLE) == 2.0, "oversampling cycles to 4x");
    panel.pointerDown(shared, state, 686, 32, false);
    panel.pointerUp();
    check(shared.get(P_OVERSAMPLE) == 0.0, "oversampling cycles back to off");
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // Opening the list applies the preset under the cursor, not just on arrows.
    Shared shared;
    shared.set(P_MODEL, 0);
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);

    panel.pointerDown(shared, state, 200, 32, false);  // open the list
    panel.pointerUp();
    panel.draw(cr, shared, state);

    int applied = -1;
    for (int y = 70; y < 420 && applied < 0; y += 4) {
      panel.pointerDown(shared, state, 200, y, false);
      panel.pointerUp();
      if (state.presetIndex >= 0) {
        applied = state.presetIndex;
      }
    }
    check(applied >= 0, "clicking the list applies a preset");
    check(state.presetOpen == 0, "the list closes after selection");
    if (applied >= 0) {
      std::printf("  applied=%d '%s' expected model=%d actual=%.0f\n", applied,
                  kPresets[applied].name, kPresets[applied].model,
                  shared.get(P_MODEL));
      check(shared.get(P_MODEL) == kPresets[applied].model,
            "list selection switches to the preset's model");
    }

    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // Typed values map to the physical units of the EXTRA models.
    Shared shared;
    shared.set(P_MODEL, 0);  // 670
    double v = -1.0;
    check(parseParamValue(shared, P_RELEASE, "3", &v) &&
              std::fabs(v - 0.4) < 1e-9,
          "670 typed 3 selects time position 3");
    check(parseParamValue(shared, P_RELEASE, "5 s", &v) &&
              std::fabs(v - 0.6) < 1e-6,
          "670 typed 5 s selects position 4");
    check(formatParamValue(shared, P_RELEASE, 0.4) == "2 s",
          "670 time position 3 reads as 2 s");
    check(formatParamValue(shared, P_THRESHOLD, 0.5) == "5.0",
          "670 threshold reads on the hardware 0-10 scale");
    Shared s160;
    s160.set(P_MODEL, 1);
    check(formatParamValue(s160, P_RATIO, 4.0) == "3.9:1",
          "160 compression reads as a ratio");
    Shared s2254;
    s2254.set(P_MODEL, 3);
    check(formatParamValue(s2254, P_DISTORTION, 1.0) == "On" &&
              formatParamValue(s2254, P_DISTORTION, 0.0) == "Off",
          "2254 limiter toggle reads On/Off");
    Shared s436;
    s436.set(P_MODEL, 5);
    check(formatParamValue(s436, P_RATIO, 1.0) == "Limit" &&
              formatParamValue(s436, P_RATIO, 0.0) == "Compress",
          "436 ratio reads Compress/Limit");
    check(parseParamValue(s436, P_RATIO, "limit", &v) &&
              std::fabs(v - 1.0) < 1e-9,
          "436 typed Limit");
    Shared sMini;
    sMini.set(P_MODEL, 7);
    check(formatParamValue(sMini, P_SAT_DRIVE, 0.6) == "60%",
          "Mini crunch reads percent");
  }

  {
    // Double-click restores the current preset's value, not the factory
    // default the preset overrides.  The first preset is 670 Vocal Glue and
    // sets the time-constant knob.
    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);

    panel.pointerDown(shared, state, 72 + 330 - 18, 32, false);  // first preset
    panel.pointerUp();
    const double presetRelease = shared.get(P_RELEASE);
    double expectedRelease = -1.0;
    for (const PresetValue& v : kPresets[0].values) {
      if (v.param == static_cast<int>(P_RELEASE)) {
        expectedRelease = v.value;
      }
    }
    check(expectedRelease >= 0.0 &&
              std::fabs(presetRelease - expectedRelease) < 1e-6,
          "preset sets the time-constant value");

    shared.set(P_RELEASE, 0.95);
    panel.pointerDown(shared, state, 400, 424, false);  // single click
    panel.pointerUp();
    check(std::fabs(shared.get(P_RELEASE) - 0.95) < 1e-6,
          "single click leaves the knob alone");

    panel.pointerDown(shared, state, 400, 424, false);  // double click
    panel.pointerUp();
    check(std::fabs(shared.get(P_RELEASE) - presetRelease) < 1e-6,
          "double click restores the preset value");

    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // With no preset loaded, double-click falls back to the parameter default.
    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);
    shared.set(P_RELEASE, 0.95);
    panel.pointerDown(shared, state, 400, 424, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 400, 424, false);
    panel.pointerUp();
    check(std::fabs(shared.get(P_RELEASE) - kParamSpecs[P_RELEASE].def) < 1e-6,
          "double click without a preset restores the default");
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // Full user preset workflow: save, recall, rename, duplicate, export,
    // delete and import.  Keep every file in a temporary XDG/HOME tree.
    namespace fs = std::filesystem;
    const fs::path root =
        fs::temp_directory_path() / "comp-suite-extra-preset-test";
    fs::remove_all(root);
    fs::create_directories(root / "config");
    fs::create_directories(root / "home");
    const std::string oldXdg = std::getenv("XDG_CONFIG_HOME")
                                   ? std::getenv("XDG_CONFIG_HOME")
                                   : "";
    const std::string oldHome =
        std::getenv("HOME") ? std::getenv("HOME") : "";
    setenv("XDG_CONFIG_HOME", (root / "config").string().c_str(), 1);
    setenv("HOME", (root / "home").string().c_str(), 1);

    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);

    shared.set(P_THRESHOLD, 0.73);
    const double savedThreshold = shared.get(P_THRESHOLD);

    // Open the browser and press SAVE.
    panel.pointerDown(shared, state, 72 + 165, 32, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 100, 450, false);
    panel.pointerUp();
    check(state.savePreset, "SAVE opens the name field");
    for (char c : std::string("Test Preset")) {
      panel.textKey(shared, state, 0, c);
    }
    panel.textKey(shared, state, Panel::kTextEnter, 0);
    check(state.userPresets.size() == 1, "user preset is written");
    check(state.presetIndex == kPresetCount, "saved preset becomes active");
    check(state.userPresets[0].name == "Test Preset",
          "saved preset keeps its name");

    shared.set(P_THRESHOLD, 0.12);
    panel.applyPreset(shared, state, state.presetIndex);
    check(std::fabs(shared.get(P_THRESHOLD) - savedThreshold) < 1e-9,
          "user preset recalls every parameter");

    // Rename.
    panel.pointerDown(shared, state, 72 + 165, 32, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 100, 480, false);
    panel.pointerUp();
    check(state.renamePreset, "RENAME opens the name field");
    for (char c : std::string("Renamed Preset")) {
      panel.textKey(shared, state, 0, c);
    }
    panel.textKey(shared, state, Panel::kTextEnter, 0);
    check(state.userPresets.size() == 1 &&
              state.userPresets[0].name == "Renamed Preset",
          "user preset renames");

    // Duplicate.
    panel.pointerDown(shared, state, 72 + 165, 32, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 180, 450, false);
    panel.pointerUp();
    check(state.userPresets.size() == 2, "DUPLICATE creates a second preset");

    // Export the active duplicate.
    panel.pointerDown(shared, state, 72 + 165, 32, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 250, 480, false);
    panel.pointerUp();
    const fs::path exported =
        userPresetExportDir() / (std::string("Renamed Preset copy") +
                                 kUserPresetExt);
    check(fs::exists(exported), "EXPORT writes a preset file");

    // Delete the active duplicate: first click confirms, second deletes.
    panel.pointerDown(shared, state, 72 + 165, 32, false);
    panel.pointerUp();
    panel.pointerDown(shared, state, 180, 480, false);
    panel.pointerUp();
    check(state.deletePresetConfirm, "DELETE asks for confirmation");
    panel.pointerDown(shared, state, 180, 480, false);
    panel.pointerUp();
    check(state.userPresets.size() == 1, "DELETE removes the user preset");

    // Import the exported file back.
    check(panel.importDroppedFile(shared, state, exported.string()),
          "IMPORT accepts a dropped preset file");
    check(state.userPresets.size() == 2, "import adds a preset");

    if (!oldXdg.empty()) setenv("XDG_CONFIG_HOME", oldXdg.c_str(), 1);
    else unsetenv("XDG_CONFIG_HOME");
    if (!oldHome.empty()) setenv("HOME", oldHome.c_str(), 1);
    else unsetenv("HOME");
    fs::remove_all(root);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }


  {
    // The global mid/side cycle lives on the Output page.
    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);
    shared.set(P_MS_MODE, 0.0);
    panel.pointerDown(shared, state, 886, 342, false);
    panel.pointerUp();
    check(shared.get(P_MS_MODE) == 1.0, "stereo mode cycles to M/S");
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  {
    // Model tabs select their model; the 2254's side-chain page swaps the
    // SC HPF knob for the limiter toggle.
    Shared shared;
    Panel panel;
    PanelState state;
    cairo_surface_t* surf =
        cairo_image_surface_create(CAIRO_FORMAT_RGB24, kPanelWidth, kPanelHeight);
    cairo_t* cr = cairo_create(surf);
    panel.draw(cr, shared, state);
    auto clickTab = [&](const char* name) {
      for (const auto& r : panel.widgetRects()) {
        if (r.param == P_MODEL && r.label && std::strcmp(r.label, name) == 0) {
          panel.pointerDown(shared, state, r.x + r.w * 0.5,
                            r.y + r.h * 0.5, false);
          panel.pointerUp();
          return true;
        }
      }
      return false;
    };
    check(clickTab("2254"), "2254 tab is present");
    check(shared.get(P_MODEL) == 3.0, "2254 tab selects 2254");
    state.rightPage = 0;
    panel.draw(cr, shared, state);
    bool hasHpf = false;
    bool hasLimiterToggle = false;
    for (const auto& r : panel.widgetRects()) {
      hasHpf = hasHpf || r.param == P_SC_HPF;
      hasLimiterToggle = hasLimiterToggle || r.param == P_DISTORTION;
    }
    check(hasHpf && !hasLimiterToggle, "2254 side-chain page shows SC HPF only");
    state.rightPage = 1;
    panel.draw(cr, shared, state);
    hasHpf = false;
    hasLimiterToggle = false;
    for (const auto& r : panel.widgetRects()) {
      hasHpf = hasHpf || r.param == P_SC_HPF;
      hasLimiterToggle = hasLimiterToggle || r.param == P_DISTORTION;
    }
    check(!hasHpf && hasLimiterToggle, "2254 output page shows the limiter toggle");
    check(clickTab("670"), "670 tab is present");
    check(shared.get(P_MODEL) == 0.0, "670 tab selects 670");
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
  }

  std::printf("%d failure(s)\n", gFailures);
  return gFailures == 0 ? 0 : 1;
}
