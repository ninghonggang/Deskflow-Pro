/*
 * Deskflow-Pro — serializes Win32 clipboard I/O off the hook/window thread.
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>

//! Runs OpenClipboard / reads / promise install on a dedicated thread.
class MSWindowsClipboardWorker
{
public:
  using Task = std::function<void()>;

  MSWindowsClipboardWorker() = default;
  ~MSWindowsClipboardWorker();

  MSWindowsClipboardWorker(const MSWindowsClipboardWorker &) = delete;
  MSWindowsClipboardWorker &operator=(const MSWindowsClipboardWorker &) = delete;

  void start();
  void stop();

  void post(Task task);

  //! Schedule a single retry; returns false if the worker is stopping.
  bool postRetry(Task task, uint32_t delayMs);

  static constexpr UINT kWorkerDoneMessage = WM_APP + 0x0030;

private:
  void run();

  std::mutex m_mutex;
  std::condition_variable m_cv;
  std::deque<Task> m_queue;
  std::thread m_thread;
  bool m_running = false;
  bool m_stop = false;
};