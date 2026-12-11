/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace deskflow {

//! One display of a computer, in that computer's own coordinates.
struct DisplayRect
{
  int32_t x = 0;
  int32_t y = 0;
  int32_t w = 0;
  int32_t h = 0;

  bool contains(int32_t px, int32_t py) const
  {
    return px >= x && px < x + w && py >= y && py < y + h;
  }

  bool operator==(const DisplayRect &) const = default;
};

//! Layout names number displays from 1, so a computer reports at most this many.
inline constexpr std::size_t kMaxDisplays = 255;

//! Orders displays the way layout names number them: left to right, then top to bottom.
//! A rectangle reported twice, as a mirrored pair is, appears once.
std::vector<DisplayRect> orderDisplays(std::vector<DisplayRect> displays);

//! The DDSP message body: x, y, w and h of each display in order.
std::vector<uint32_t> encodeDisplays(const std::vector<DisplayRect> &displays);

//! Parses a DDSP message body. Returns nothing if it is not a valid display list:
//! a display must have a size, and its right and bottom ends must fit in 32 bits.
std::optional<std::vector<DisplayRect>> decodeDisplays(const std::vector<uint32_t> &values);

} // namespace deskflow
