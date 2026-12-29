/*
 * Deskflow-Pro — serializes Win32 clipboard I/O off the hook/window thread.
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

//! Runs OpenClipboard / reads / promise install on a dedicated thread.
class MSWindowsClipboardWorker
{
public:
  using Task = std::function<void()>;
  using Clock = std::chrono::steady_clock;

  MSWindowsClipboardWorker() = default;
  ~MSWindowsClipboardWorker();

  MSWindowsClipboardWorker(const MSWindowsClipboardWorker &) = delete;
  MSWindowsClipboardWorker &operator=(const MSWindowsClipboardWorker &) = delete;

  void start();
  void stop();

  void post(Task task);

  //! Enqueue after a delay without blocking other queued tasks (retries).
  void postAfter(Task task, uint32_t delayMs);

  static constexpr UINT kWorkerDoneMessage = WM_APP + 0x0030;

private:
  struct DelayedTask
  {
    Clock::time_point runAt;
    Task task;
  };

  void promoteReadyDelayedTasks(const std::unique_lock<std::mutex> &lock);
  Clock::time_point nextWakeTime(const std::unique_lock<std::mutex> &lock) const;

  void run();

  std::mutex m_mutex;
  std::condition_variable m_cv;
  std::deque<Task> m_queue;
  std::vector<DelayedTask> m_delayed;
  std::thread m_thread;
  bool m_running = false;
  bool m_stop = false;
};