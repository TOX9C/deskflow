/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/DirectionTypes.h"
#include "deskflow/Displays.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace deskflow::server {

class Config;

//! What a connected computer reported about its screen.
struct ComputerGeometry
{
  DisplayRect shape;
  std::vector<DisplayRect> displays; //!< empty when the computer does not report them
};

//! A connected layout cell, and the rectangle that bounds the cursor while it is there.
struct Region
{
  std::string cell;
  DisplayRect bounds;
};

/*!
The rectangle that bounds the cursor on a computer. That is the display the
layout targets when the computer reported it, and the whole computer otherwise.
*/
DisplayRect cursorBounds(const ComputerGeometry &computer, std::optional<uint8_t> display);

//! Position of a point along the edge \p dir of \p bounds, from 0 to 1.
float mapToFraction(const DisplayRect &bounds, Direction dir, int32_t x, int32_t y);

//! Inverse of mapToFraction: sets the coordinate of \p x or \p y that runs along the edge.
void mapToPixel(const DisplayRect &bounds, Direction dir, float f, int32_t &x, int32_t &y);

/*!
Finds where the cursor goes when it leaves a region of the layout. Works on
layout cell names and rectangles only, so it knows nothing about clients.
*/
class DisplayRouter
{
public:
  //! Returns the geometry of a connected computer, or nothing when it is not connected.
  using GeometryLookup = std::function<std::optional<ComputerGeometry>(const std::string &computer)>;

  DisplayRouter(const Config &config, GeometryLookup lookup);

  //! The region of a layout cell, or nothing when its computer is not connected.
  std::optional<Region> region(const std::string &cell) const;

  /*!
  The display of \p computer whose layout cell holds the cursor at \p x, \p y,
  or nothing for the whole computer. That is the display under the cursor
  when the layout has a cell for it. Otherwise it is the whole computer when
  the layout links the computer's own name, or else the nearest display
  that has a cell, and \p x, \p y move onto that display. When the computer
  reported none of the displays that have a cell, it is the first of them,
  which spans the whole computer. A layout with no display cells for the
  computer always gets the whole computer.
  */
  std::optional<uint8_t> displayAt(const std::string &computer, int32_t &x, int32_t &y) const;

  /*!
  The first connected region beyond side \p dir of \p src, skipping cells
  whose computer is not connected. Maps the coordinate of \p x or \p y that
  runs along the edge onto that region.
  */
  std::optional<Region> neighbor(const Region &src, Direction dir, int32_t &x, int32_t &y) const;

  /*!
  The region that the point \p x, \p y lands in when it has crossed side \p dir
  of \p src, skipping regions that it crosses entirely. Maps the point into it.
  */
  std::optional<Region> mapToNeighbor(const Region &src, Direction dir, int32_t &x, int32_t &y) const;

private:
  const Config &m_config;
  GeometryLookup m_lookup;
};

} // namespace deskflow::server
