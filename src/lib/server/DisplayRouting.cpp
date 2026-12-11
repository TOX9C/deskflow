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

#include <algorithm>
#include <array>
#include <cassert>
#include <iterator>
#include <tuple>
#include <utility>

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

//! The displays of \p computer that the layout has a cell for, in order.
std::vector<uint8_t> displayCells(const Config &config, const std::string &computer)
{
  std::vector<uint8_t> displays;
  for (const auto &cell : config) {
    if (const auto target = DisplayTarget::parse(cell); target.display && target.computer == computer) {
      displays.push_back(*target.display);
    }
  }
  std::ranges::sort(displays);
  return displays;
}

bool isLinked(const Config &config, const std::string &cell)
{
  using enum Direction;
  return std::ranges::any_of(std::array{Left, Right, Top, Bottom}, [&](Direction dir) {
    return config.hasNeighbor(cell, dir);
  });
}

//! The point of \p bounds nearest to \p x, \p y.
std::pair<int32_t, int32_t> nearestPoint(const DisplayRect &bounds, int32_t x, int32_t y)
{
  return {std::clamp(x, bounds.x, bounds.x + bounds.w - 1), std::clamp(y, bounds.y, bounds.y + bounds.h - 1)};
}

// in double: the squared distance between two int32 points can exceed int64
double distanceSquared(const DisplayRect &bounds, int32_t x, int32_t y)
{
  const auto [nx, ny] = nearestPoint(bounds, x, y);
  const auto dx = static_cast<double>(nx) - x;
  const auto dy = static_cast<double>(ny) - y;
  return dx * dx + dy * dy;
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

std::optional<uint8_t> DisplayRouter::displayAt(const std::string &computer, int32_t &x, int32_t &y) const
{
  const auto cells = displayCells(m_config, computer);
  if (cells.empty()) {
    return std::nullopt;
  }

  const auto geometry = m_lookup(computer);
  const auto displays = geometry ? geometry->displays : std::vector<DisplayRect>{};
  std::vector<uint8_t> reported;
  std::ranges::copy_if(cells, std::back_inserter(reported), [&displays](uint8_t display) {
    return display <= displays.size();
  });
  const auto rect = [&displays](uint8_t display) { return displays[display - 1]; };

  if (const auto under = std::ranges::find_if(reported, [&](uint8_t d) { return rect(d).contains(x, y); });
      under != reported.end()) {
    return *under;
  }
  if (isLinked(m_config, computer)) {
    return std::nullopt;
  }
  if (reported.empty()) {
    // the bounds of a display the computer did not report are the whole computer
    return cells.front();
  }

  const auto nearest = std::ranges::min(reported, {}, [&](uint8_t d) { return distanceSquared(rect(d), x, y); });
  std::tie(x, y) = nearestPoint(rect(nearest), x, y);
  return nearest;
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
