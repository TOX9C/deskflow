/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/Displays.h"

#include <algorithm>
#include <limits>
#include <tuple>

namespace deskflow {

namespace {
constexpr std::size_t kValuesPerDisplay = 4;
constexpr auto kMax = std::numeric_limits<int32_t>::max();
} // namespace

std::vector<DisplayRect> orderDisplays(std::vector<DisplayRect> displays)
{
  std::ranges::stable_sort(displays, [](const DisplayRect &a, const DisplayRect &b) {
    return std::tie(a.x, a.y) < std::tie(b.x, b.y);
  });
  // a mirrored pair reports the same rectangle twice but is one place for the cursor
  const auto duplicates = std::ranges::unique(displays);
  displays.erase(duplicates.begin(), duplicates.end());
  return displays;
}

std::vector<uint32_t> encodeDisplays(const std::vector<DisplayRect> &displays)
{
  std::vector<uint32_t> values;
  values.reserve(displays.size() * kValuesPerDisplay);
  for (const auto &display : displays) {
    values.push_back(static_cast<uint32_t>(display.x));
    values.push_back(static_cast<uint32_t>(display.y));
    values.push_back(static_cast<uint32_t>(display.w));
    values.push_back(static_cast<uint32_t>(display.h));
  }
  return values;
}

std::optional<std::vector<DisplayRect>> decodeDisplays(const std::vector<uint32_t> &values)
{
  if (values.size() % kValuesPerDisplay != 0 || values.size() / kValuesPerDisplay > kMaxDisplays) {
    return std::nullopt;
  }

  std::vector<DisplayRect> displays;
  displays.reserve(values.size() / kValuesPerDisplay);
  for (std::size_t i = 0; i < values.size(); i += kValuesPerDisplay) {
    const DisplayRect display{
        static_cast<int32_t>(values[i]), static_cast<int32_t>(values[i + 1]), static_cast<int32_t>(values[i + 2]),
        static_cast<int32_t>(values[i + 3])
    };
    if (display.w <= 0 || display.h <= 0 || display.x > kMax - display.w || display.y > kMax - display.h) {
      return std::nullopt;
    }
    displays.push_back(display);
  }
  return displays;
}

} // namespace deskflow
