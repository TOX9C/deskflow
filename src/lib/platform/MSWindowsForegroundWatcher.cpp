/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsForegroundWatcher.h"

#include "base/Log.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cwchar>

MSWindowsForegroundWatcher *MSWindowsForegroundWatcher::s_instance = nullptr;

namespace {

bool isShell(HWND window)
{
  std::array<wchar_t, 32> className{};
  if (GetClassNameW(window, className.data(), static_cast<int>(className.size())) == 0) {
    return false;
  }
  return std::wcscmp(className.data(), L"Progman") == 0 || std::wcscmp(className.data(), L"WorkerW") == 0;
}

std::string toUtf8(const std::wstring &text)
{
  const auto length = static_cast<int>(text.size());
  const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr);
  std::string result(size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(), size, nullptr, nullptr);
  return result;
}

DWORD processOf(HWND window)
{
  DWORD processId = 0;
  GetWindowThreadProcessId(window, &processId);
  return processId;
}

std::wstring exeOfProcess(DWORD processId)
{
  HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
  if (process == nullptr) {
    return {};
  }

  // a long path can pass MAX_PATH, up to the longest path Windows allows
  constexpr DWORD kLongestPath = 32768;
  std::wstring path(MAX_PATH, L'\0');
  auto size = static_cast<DWORD>(path.size());
  BOOL found = QueryFullProcessImageNameW(process, 0, path.data(), &size);
  while (!found && GetLastError() == ERROR_INSUFFICIENT_BUFFER && path.size() < kLongestPath) {
    path.resize(std::min<std::size_t>(path.size() * 2, kLongestPath));
    size = static_cast<DWORD>(path.size());
    found = QueryFullProcessImageNameW(process, 0, path.data(), &size);
  }
  CloseHandle(process);
  if (!found) {
    return {};
  }

  path.resize(size);
  return path.substr(path.find_last_of(L'\\') + 1);
}

// the window of a store app belongs to the process of the app, and sits inside a frame window
// that belongs to ApplicationFrameHost.exe
HWND hostedAppWindow(HWND frame)
{
  struct Search
  {
    DWORD frameProcess;
    HWND app;
  } search{processOf(frame), nullptr};

  EnumChildWindows(
      frame,
      [](HWND child, LPARAM data) -> BOOL {
        auto &search = *reinterpret_cast<Search *>(data);
        std::array<wchar_t, 64> className{};
        if (GetClassNameW(child, className.data(), static_cast<int>(className.size())) != 0 &&
            std::wcscmp(className.data(), L"Windows.UI.Core.CoreWindow") == 0 &&
            processOf(child) != search.frameProcess) {
          search.app = child;
          return FALSE;
        }
        return TRUE;
      },
      reinterpret_cast<LPARAM>(&search)
  );
  return search.app;
}

std::string exeOf(HWND window)
{
  auto exe = exeOfProcess(processOf(window));
  if (_wcsicmp(exe.c_str(), L"ApplicationFrameHost.exe") == 0) {
    if (HWND app = hostedAppWindow(window); app != nullptr) {
      exe = exeOfProcess(processOf(app));
    }
  }
  return toUtf8(exe);
}

bool coversMonitor(HWND window)
{
  if (IsIconic(window)) {
    return false;
  }

  // a maximized window with a title bar is not a game, even when an
  // auto-hidden taskbar lets it reach every edge of the monitor
  const auto style = GetWindowLongPtrW(window, GWL_STYLE);
  if (IsZoomed(window) && (style & WS_CAPTION) == WS_CAPTION) {
    return false;
  }

  RECT bounds;
  HMONITOR monitor = MonitorFromWindow(window, MONITOR_DEFAULTTONULL);
  MONITORINFO info{};
  info.cbSize = sizeof(info);
  if (!GetWindowRect(window, &bounds) || monitor == nullptr || !GetMonitorInfoW(monitor, &info)) {
    return false;
  }

  const RECT &screen = info.rcMonitor;
  return bounds.left <= screen.left && bounds.top <= screen.top && bounds.right >= screen.right &&
         bounds.bottom >= screen.bottom;
}

} // namespace

MSWindowsForegroundWatcher::MSWindowsForegroundWatcher(Callback callback) : m_callback(std::move(callback))
{
  assert(s_instance == nullptr);
  s_instance = this;

  m_foregroundHook = SetWinEventHook(
      EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr, &MSWindowsForegroundWatcher::onWinEvent, 0, 0,
      WINEVENT_OUTOFCONTEXT
  );
  if (m_foregroundHook == nullptr) {
    LOG_WARN("game lock can't watch the foreground window, error %lu", GetLastError());
  }

  check();
}

MSWindowsForegroundWatcher::~MSWindowsForegroundWatcher()
{
  if (m_locationHook != nullptr) {
    UnhookWinEvent(m_locationHook);
  }
  if (m_foregroundHook != nullptr) {
    UnhookWinEvent(m_foregroundHook);
  }
  s_instance = nullptr;
}

void CALLBACK
MSWindowsForegroundWatcher::onWinEvent(HWINEVENTHOOK, DWORD event, HWND window, LONG object, LONG child, DWORD, DWORD)
{
  if (s_instance == nullptr) {
    return;
  }

  // location events also fire for the caret, scroll bars and child windows
  if (event == EVENT_OBJECT_LOCATIONCHANGE &&
      (object != OBJID_WINDOW || child != CHILDID_SELF || window != GetForegroundWindow())) {
    return;
  }

  s_instance->check();
}

void MSWindowsForegroundWatcher::check()
{
  HWND window = GetForegroundWindow();
  watchLocationOf(window);

  std::string exe;
  bool covers = false;
  if (window != nullptr && !isShell(window)) {
    exe = exeOf(window);
    covers = coversMonitor(window);
  }

  if (m_reported && exe == m_exe && covers == m_coversMonitor) {
    return;
  }
  m_reported = true;
  m_exe = exe;
  m_coversMonitor = covers;

  LOG_DEBUG("foreground app \"%s\"%s", exe.c_str(), covers ? " covers its monitor" : "");
  m_callback(exe, covers);
}

void MSWindowsForegroundWatcher::watchLocationOf(HWND window)
{
  DWORD processId = 0;
  if (window != nullptr) {
    GetWindowThreadProcessId(window, &processId);
  }
  if (processId == m_locationProcess) {
    return;
  }

  if (m_locationHook != nullptr) {
    UnhookWinEvent(m_locationHook);
    m_locationHook = nullptr;
  }
  m_locationProcess = processId;
  if (processId == 0) {
    return;
  }

  // a game that switches between windowed and full screen moves its window
  // without a change of foreground
  m_locationHook = SetWinEventHook(
      EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, &MSWindowsForegroundWatcher::onWinEvent,
      processId, 0, WINEVENT_OUTOFCONTEXT
  );
}
