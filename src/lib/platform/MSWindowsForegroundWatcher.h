/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <functional>
#include <string>

//! Reports the app that owns the foreground window each time it or its size changes.
/*!
The hooks deliver events to the thread that creates the watcher, so that
thread must pump messages. The server's main thread does. Only one watcher
may exist at a time.
*/
class MSWindowsForegroundWatcher
{
public:
  //! \p exe is the file name of the app, empty for the desktop or when it can't be read
  using Callback = std::function<void(const std::string &exe, bool coversMonitor)>;

  explicit MSWindowsForegroundWatcher(Callback callback);
  ~MSWindowsForegroundWatcher();

  MSWindowsForegroundWatcher(const MSWindowsForegroundWatcher &) = delete;
  MSWindowsForegroundWatcher &operator=(const MSWindowsForegroundWatcher &) = delete;

private:
  static void CALLBACK
  onWinEvent(HWINEVENTHOOK hook, DWORD event, HWND window, LONG object, LONG child, DWORD thread, DWORD time);

  void check();
  void watchLocationOf(HWND window);

  Callback m_callback;
  HWINEVENTHOOK m_foregroundHook = nullptr;
  HWINEVENTHOOK m_locationHook = nullptr;
  DWORD m_locationProcess = 0;

  bool m_reported = false;
  std::string m_exe;
  bool m_coversMonitor = false;

  static MSWindowsForegroundWatcher *s_instance;
};
