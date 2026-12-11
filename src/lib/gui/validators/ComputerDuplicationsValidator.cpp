/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2021 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ComputerDuplicationsValidator.h"
#include "gui/config/ComputerList.h"

namespace validators {

ComputerDuplicationsValidator::ComputerDuplicationsValidator(
    const QString &message, const ComputerList *pComputers, const Computer *pEdited, std::function<int()> display
)
    : IStringValidator(message),
      m_pComputerList(pComputers),
      m_pEdited(pEdited),
      m_display(std::move(display))
{
  // do nothing
}

bool ComputerDuplicationsValidator::validate(const QString &input) const
{
  return m_pComputerList == nullptr || !m_pComputerList->hasTile(input, m_display(), m_pEdited);
}

} // namespace validators
