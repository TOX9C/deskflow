/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2021 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "LineEditValidator.h"

#include <functional>

class Computer;
class ComputerList;

namespace validators {
class ValidationError;

class ComputerLineNameValidator : public LineEditValidator
{
  Q_OBJECT
public:
  //! \p display gives the display the edited tile \p pEdited stands for, as the name is typed
  ComputerLineNameValidator(
      QLineEdit *lineEdit, ValidationError *error, const ComputerList *pComputers, const Computer *pEdited,
      std::function<int()> display
  );
};

} // namespace validators
