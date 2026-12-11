/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2021 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "IStringValidator.h"

#include <functional>

class Computer;
class ComputerList;

namespace validators {

//! Rejects a name when another tile already stands for the same display of that computer
class ComputerDuplicationsValidator : public IStringValidator
{
  const ComputerList *m_pComputerList = nullptr;
  const Computer *m_pEdited = nullptr;
  std::function<int()> m_display;

public:
  ComputerDuplicationsValidator(
      const QString &message, const ComputerList *pComputers, const Computer *pEdited, std::function<int()> display
  );
  bool validate(const QString &input) const override;
};

} // namespace validators
