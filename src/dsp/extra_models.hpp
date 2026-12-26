// Comp Suite Extra — extra_models.hpp
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Bank of the nine Comp Suite EXTRA models.  The DSP itself lives in
// hearth-dsp (hdsp/modules/comp/), shared with future Suite Rack modules;
// this file only maps the plug-in's normalised controls onto each model's
// own control struct and dispatches by Model index.
#pragma once

#include <algorithm>
#include <cmath>

#include <hdsp/modules/comp/extra.hpp>

#include "common.hpp"
#include "controls.hpp"

namespace comp {

class ExtraBank {
public:
  void prepare(float sampleRate) noexcept {
    sr_ = sampleRate > 0.0f ? sampleRate : 48000.0f;
    f670_.prepare(sr_);
    d160_.prepare(sr_);
    twin78_.prepare(sr_);
    n2254_.prepare(sr_);
    sta_.prepare(sr_);
    a436_.prepare(sr_);
    f864_.prepare(sr_);
    mini_.prepare(sr_);
    ds1_.prepare(sr_);
    resetAll();
  }

  void resetAll() noexcept {
    f670_.reset();
    d160_.reset();
    twin78_.reset();
    n2254_.reset();
    sta_.reset();
    a436_.reset();
    f864_.reset();
    mini_.reset();
    ds1_.reset();
  }

  void reset(int index) noexcept {
    switch (static_cast<Model>(index)) {
      case Model::F670: f670_.reset(); break;
      case Model::D160: d160_.reset(); break;
      case Model::Twin78: twin78_.reset(); break;
      case Model::N2254: n2254_.reset(); break;
      case Model::Sta: sta_.reset(); break;
      case Model::A436: a436_.reset(); break;
      case Model::F864: f864_.reset(); break;
      case Model::Mini: mini_.reset(); break;
      case Model::Ds1: ds1_.reset(); break;
      default: break;
    }
  }

  void apply(int index, const Controls& c) noexcept {
    namespace hc = hdsp::modules::comp;
    switch (static_cast<Model>(index)) {
      case Model::F670: {
        hc::Fairchild670Controls m;
        m.input = c.input;
        m.threshold = c.threshold;
        m.timeConst = clampf(c.release, 0.0f, 1.0f) * 5.0f;
        m.link = c.link;
        m.output = c.output;
        f670_.setControls(m);
        break;
      }
      case Model::D160: {
        hc::Dbx160Controls m;
        m.threshold = c.threshold;
        // Ratio is the shared stepped ladder 0..8; the dbx compression
        // control spans 1:1..20:1 across it.
        m.compression = clampf(c.ratio / 8.0f, 0.0f, 1.0f);
        m.knee = c.knee;
        m.output = c.output;
        d160_.setControls(m);
        break;
      }
      case Model::Twin78: {
        hc::Urei1178Controls m;
        m.input = c.input;
        m.attack = c.attack;
        m.release = c.release;
        m.ratio = c.ratio;
        m.link = c.link;
        m.output = c.output;
        twin78_.setControls(m);
        break;
      }
      case Model::N2254: {
        hc::Neve2254Controls m;
        m.threshold = c.threshold;
        m.ratio = c.ratio;
        m.attack = c.attack;
        m.release = c.release;
        m.makeup = c.makeup;
        m.sidechainHpf = c.sidechainHpf;
        m.limiter = c.distortion > 0.1f;
        n2254_.setControls(m);
        break;
      }
      case Model::Sta: {
        hc::StaLevelControls m;
        m.input = c.input;
        m.release = c.release;
        m.output = c.output;
        sta_.setControls(m);
        break;
      }
      case Model::A436: {
        hc::Altec436Controls m;
        m.input = c.input;
        m.release = c.release;
        m.output = c.output;
        m.limit = c.ratio >= 0.5f;
        a436_.setControls(m);
        break;
      }
      case Model::F864: {
        hc::Federal864Controls m;
        m.input = c.input;
        m.bias = c.knee;
        m.output = c.output;
        f864_.setControls(m);
        break;
      }
      case Model::Mini: {
        hc::MiniLimiterControls m;
        m.drive = c.input;
        m.crunch = c.satDrive;
        m.output = c.output;
        mini_.setControls(m);
        break;
      }
      case Model::Ds1: {
        hc::DrawmerDs1Controls m;
        m.threshold = c.threshold;
        m.ratio = c.ratio;
        m.attack = c.attack;
        m.release = c.release;
        m.output = c.output;
        m.autoRelease = c.vcaAutoRelease;
        ds1_.setControls(m);
        break;
      }
      default:
        break;
    }
  }

  float process(int index, float& l, float& r,
                const SidechainFrame& sc) noexcept {
    switch (static_cast<Model>(index)) {
      case Model::F670: return f670_.process(l, r, sc);
      case Model::D160: return d160_.process(l, r, sc);
      case Model::Twin78: return twin78_.process(l, r, sc);
      case Model::N2254: return n2254_.process(l, r, sc);
      case Model::Sta: return sta_.process(l, r, sc);
      case Model::A436: return a436_.process(l, r, sc);
      case Model::F864: return f864_.process(l, r, sc);
      case Model::Mini: return mini_.process(l, r, sc);
      case Model::Ds1: return ds1_.process(l, r, sc);
      default: return 0.0f;
    }
  }

private:
  float sr_ = 48000.0f;
  hdsp::modules::comp::Fairchild670 f670_;
  hdsp::modules::comp::Dbx160 d160_;
  hdsp::modules::comp::Urei1178 twin78_;
  hdsp::modules::comp::Neve2254 n2254_;
  hdsp::modules::comp::StaLevel sta_;
  hdsp::modules::comp::Altec436 a436_;
  hdsp::modules::comp::Federal864 f864_;
  hdsp::modules::comp::MiniLimiter mini_;
  hdsp::modules::comp::DrawmerDs1 ds1_;
};

} // namespace comp
