/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace deskflow::server {

//! A layout cell: a whole computer, or one of its displays when named like "MacBook-Air#2".
struct DisplayTarget
{
  std::string computer;
  std::optional<uint8_t> display; //!< 1-based, or none for the whole computer

  //! Splits a cell name at its last "#n", where n is 1 to 255. Any other name is a whole computer.
  static DisplayTarget parse(const std::string &cell)
  {
    const auto hash = cell.rfind('#');
    if (hash == std::string::npos || hash == 0) {
      return {cell, std::nullopt};
    }

    const auto digits = cell.substr(hash + 1);
    if (digits.empty() || digits.size() > 3 || digits.find_first_not_of("0123456789") != std::string::npos) {
      return {cell, std::nullopt};
    }

    const auto number = std::stoi(digits);
    if (number < 1 || number > 255) {
      return {cell, std::nullopt};
    }
    return {cell.substr(0, hash), static_cast<uint8_t>(number)};
  }

  std::string cell() const
  {
    return display ? computer + "#" + std::to_string(*display) : computer;
  }
};

} // namespace deskflow::server
