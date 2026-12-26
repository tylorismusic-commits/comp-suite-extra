// Comp Suite Extra — version.hpp
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace comp {

// Keep these in step with `project(comp_suite_extra VERSION ...)` in CMakeLists.txt.
// The CLAP descriptor and the LV2 metadata both read them from here so the two
// formats cannot advertise different versions.
constexpr int kVersionMajor = 0;
constexpr int kVersionMinor = 2;
constexpr int kVersionMicro = 0;
constexpr const char* kVersion = "0.2.0";

} // namespace comp
