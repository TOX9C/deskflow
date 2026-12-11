/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CursorLockStatus.h"

#include <QCoreApplication>
#include <QFile>
#include <QRegularExpression>

#include <algorithm>
#include <utility>

namespace deskflow::gui {

std::optional<CursorLockStatus> parseCursorLockLine(const QString &line)
{
  // written by Server::publishCursorLock
  static const QRegularExpression locked(QStringLiteral(R"(cursor locked to current computer(?: \((.*)\))?\s*$)"));
  static const QRegularExpression unlocked(QStringLiteral(R"(cursor unlocked from current computer\s*$)"));

  if (const auto match = locked.match(line); match.hasMatch()) {
    return CursorLockStatus{true, match.captured(1)};
  }
  if (unlocked.match(line).hasMatch()) {
    return CursorLockStatus{};
  }
  return std::nullopt;
}

bool isCoreStartLine(const QString &line)
{
  // written by App::run
  static const QRegularExpression start(QStringLiteral(R"(\bstarting core\s*$)"));
  return start.match(line).hasMatch();
}

namespace {

//! The complete lines in the last kCursorLockLogWindow bytes of the file at \p path, and whether they are all of it
std::pair<QStringList, bool> readLogEnd(const QString &path)
{
  QFile log(path);
  if (!log.open(QIODevice::ReadOnly)) {
    return {{}, true};
  }
  const auto start = std::max<qint64>(0, log.size() - kCursorLockLogWindow);
  // reading from the byte before the window keeps its first line when that line starts the window
  log.seek(std::max<qint64>(0, start - 1));
  auto text = log.readAll();
  if (start > 0) {
    text.remove(0, text.indexOf('\n') + 1);
  }
  return {QString::fromUtf8(text).split(QLatin1Char('\n')), start == 0};
}

} // namespace

std::optional<CursorLockStatus> lastCursorLockInLog(const QString &logPath)
{
  // a full log is renamed to <log>.1, so a run that started before that goes on from the end of <log>.1
  for (const auto &path : {logPath, logPath + QStringLiteral(".1")}) {
    const auto [lines, whole] = readLogEnd(path);
    for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
      if (auto lock = parseCursorLockLine(*line); lock.has_value()) {
        return lock;
      }
      if (isCoreStartLine(*line)) {
        return std::nullopt; // the lines before are from an earlier run
      }
    }
    if (!whole) {
      return std::nullopt; // the run may have started in the part not read
    }
  }
  return std::nullopt;
}

std::optional<CursorLockStatus>
recoverCursorLock(const QString &logPath, Settings::CoreMode mode, deskflow::core::ProcessState state)
{
  // only a server locks the cursor, and the lock lines of a server that stopped tell of no lock now
  if (mode != Settings::CoreMode::Server || state != deskflow::core::ProcessState::Started) {
    return std::nullopt;
  }
  return lastCursorLockInLog(logPath);
}

QString cursorLockText(const QString &computerName, const CursorLockStatus &status)
{
  if (!status.locked) {
    return {};
  }
  if (status.reason.isEmpty()) {
    return QCoreApplication::translate("CursorLockStatus", "Locked to %1").arg(computerName);
  }
  return QCoreApplication::translate("CursorLockStatus", "Locked to %1 (%2)").arg(computerName, status.reason);
}

} // namespace deskflow::gui
