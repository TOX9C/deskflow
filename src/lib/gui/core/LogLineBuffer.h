/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QByteArray>
#include <QStringList>

namespace deskflow::gui {

//! Cuts the output of a process into whole lines, which may reach the reader over several reads
class LogLineBuffer
{
public:
  //! The lines that \p output completes, without the line endings
  QStringList append(const QByteArray &output);

  //! The text after the last line ending, for when the output ends without one
  QString takeRest();

private:
  QByteArray m_rest;
};

} // namespace deskflow::gui
