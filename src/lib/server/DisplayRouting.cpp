/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/DisplayRouting.h"

#include "base/Log.h"
#include "server/Config.h"
#include "server/DisplayTarget.h"

#include <cassert>

namespace deskflow::server {

namespace {

bool isHorizontal(Direction dir)
{
  return dir == Direction::Left || dir == Direction::Right;
}

//! Start of \p bounds on the axis that crossing side \p dir moves along.
int32_t crossingStart(const DisplayRect &bounds, Direction dir)
{
  return isHorizontal(dir) ? bounds.x : bounds.y;
}

//! Size of \p bounds on the axis that crossing side \p dir moves along.
int32_t crossingSize(const DisplayRect &bounds, Direction dir)
{
  return isHorizontal(dir) ? bounds.w : bounds.h;
}

} // namespace

DisplayRect cursorBounds(const ComputerGeometry &computer, std::optional<uint8_t> display)
{
  if (display && *display <= computer.displays.size()) {
    return computer.displays[*display - 1];
  }
  return computer.shape;
}

float mapToFraction(const DisplayRect &bounds, Direction dir, int32_t x, int32_t y)
{
  assert(dir != Direction::NoDirection);
  if (isHorizontal(dir)) {
    return (static_cast<float>(y - bounds.y) + 0.5f) / static_cast<float>(bounds.h);
  }
  return (static_cast<float>(x - bounds.x) + 0.5f) / static_cast<float>(bounds.w);
}

void mapToPixel(const DisplayRect &bounds, Direction dir, float f, int32_t &x, int32_t &y)
{
  assert(dir != Direction::NoDirection);
  if (isHorizontal(dir)) {
    y = static_cast<int32_t>(f * static_cast<float>(bounds.h)) + bounds.y;
  } else {
    x = static_cast<int32_t>(f * static_cast<float>(bounds.w)) + bounds.x;
  }
}

DisplayRouter::DisplayRouter(const Config &config, GeometryLookup lookup)
    : m_config(config),
      m_lookup(std::move(lookup))
{
}

std::optional<Region> DisplayRouter::region(const std::string &cell) const
{
  const auto target = DisplayTarget::parse(cell);
  const auto computer = m_lookup(target.computer);
  if (!computer) {
    return std::nullopt;
  }
  return Region{cell, cursorBounds(*computer, target.display)};
}

std::optional<Region> DisplayRouter::neighbor(const Region &src, Direction dir, int32_t &x, int32_t &y) const
{
  LOG_VERBOSE("find neighbor on %s of \"%s\"", Config::dirName(dir), src.cell.c_str());

  std::string srcCell = src.cell;
  float t = mapToFraction(src.bounds, dir, x, y);
  for (;;) {
    float tDst = 0.0f;
    const auto dstCell = m_config.getNeighbor(srcCell, dir, t, &tDst);
    if (dstCell.empty()) {
      LOG_VERBOSE("no neighbor on %s of \"%s\"", Config::dirName(dir), srcCell.c_str());
      return std::nullopt;
    }

    if (auto dst = region(dstCell); dst) {
      LOG_VERBOSE("\"%s\" is on %s of \"%s\" at %f", dstCell.c_str(), Config::dirName(dir), srcCell.c_str(), t);
      mapToPixel(dst->bounds, dir, tDst, x, y);
      return dst;
    }

    LOG_VERBOSE("ignored \"%s\" on %s of \"%s\"", dstCell.c_str(), Config::dirName(dir), srcCell.c_str());
    srcCell = dstCell;
    t = tDst;
  }
}

std::optional<Region> DisplayRouter::mapToNeighbor(const Region &src, Direction dir, int32_t &x, int32_t &y) const
{
  assert(dir != Direction::NoDirection);

  auto dst = neighbor(src, dir, x, y);
  if (!dst) {
    return std::nullopt;
  }

  // walk regions in a canonical space where each region starts at 0 on the
  // crossing axis, skipping any region the point has crossed entirely.
  int32_t &p = isHorizontal(dir) ? x : y;
  Region lastGood = src;
  p -= crossingStart(lastGood.bounds, dir);
  if (dir == Direction::Left || dir == Direction::Top) {
    while (dst) {
      lastGood = *dst;
      p += crossingSize(lastGood.bounds, dir);
      if (p >= 0) {
        break;
      }
      LOG_VERBOSE("skipping over \"%s\"", lastGood.cell.c_str());
      dst = neighbor(lastGood, dir, x, y);
    }
  } else {
    while (dst) {
      p -= crossingSize(lastGood.bounds, dir);
      lastGood = *dst;
      if (p < crossingSize(lastGood.bounds, dir)) {
        break;
      }
      LOG_VERBOSE("skipping over \"%s\"", lastGood.cell.c_str());
      dst = neighbor(lastGood, dir, x, y);
    }
  }
  p += crossingStart(lastGood.bounds, dir);
  return lastGood;
}

} // namespace deskflow::server
