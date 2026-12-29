/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardWorker.h"

#include "base/Log.h"

#include <algorithm>
#include <ole2.h>

MSWindowsClipboardWorker::~MSWindowsClipboardWorker()
{
  stop();
}

void MSWindowsClipboardWorker::start()
{
  std::scoped_lock lock(m_mutex);
  if (m_running) {
    return;
  }
  m_stop = false;
  m_running = true;
  m_thread = std::thread([this] { run(); });
}

void MSWindowsClipboardWorker::stop()
{
  {
    std::scoped_lock lock(m_mutex);
    if (!m_running) {
      return;
    }
    m_stop = true;
    m_cv.notify_all();
  }
  if (m_thread.joinable()) {
    m_thread.join();
  }
  std::scoped_lock lock(m_mutex);
  m_running = false;
  m_queue.clear();
  m_delayed.clear();
}

void MSWindowsClipboardWorker::post(Task task)
{
  if (!task) {
    return;
  }
  std::scoped_lock lock(m_mutex);
  if (m_stop || !m_running) {
    return;
  }
  m_queue.push_back(std::move(task));
  m_cv.notify_one();
}

void MSWindowsClipboardWorker::postAfter(Task task, const uint32_t delayMs)
{
  if (!task) {
    return;
  }
  std::scoped_lock lock(m_mutex);
  if (m_stop || !m_running) {
    return;
  }
  m_delayed.push_back(DelayedTask{Clock::now() + std::chrono::milliseconds(delayMs), std::move(task)});
  m_cv.notify_one();
}

void MSWindowsClipboardWorker::promoteReadyDelayedTasks(const std::unique_lock<std::mutex> &)
{
  const auto now = Clock::now();
  auto notReady = [now](const DelayedTask &entry) { return entry.runAt > now; };
  const auto readyBegin = std::partition(m_delayed.begin(), m_delayed.end(), notReady);
  for (auto it = readyBegin; it != m_delayed.end(); ++it) {
    m_queue.push_back(std::move(it->task));
  }
  m_delayed.erase(readyBegin, m_delayed.end());
}

MSWindowsClipboardWorker::Clock::time_point MSWindowsClipboardWorker::nextWakeTime(
    const std::unique_lock<std::mutex> &
) const
{
  if (m_delayed.empty()) {
    return Clock::time_point::max();
  }
  auto next = m_delayed.front().runAt;
  for (const auto &entry : m_delayed) {
    next = std::min(next, entry.runAt);
  }
  return next;
}

void MSWindowsClipboardWorker::run()
{
  const HRESULT oleResult = OleInitialize(nullptr);
  const bool oleInitialized = SUCCEEDED(oleResult);
  for (;;) {
    Task task;
    {
      std::unique_lock lock(m_mutex);
      for (;;) {
        promoteReadyDelayedTasks(lock);
        if (m_stop && m_queue.empty() && m_delayed.empty()) {
          if (oleInitialized) {
            OleUninitialize();
          }
          return;
        }
        if (!m_queue.empty()) {
          task = std::move(m_queue.front());
          m_queue.pop_front();
          break;
        }
        const auto wake = nextWakeTime(lock);
        m_cv.wait_until(lock, wake, [this] { return m_stop || !m_queue.empty() || !m_delayed.empty(); });
      }
    }
    if (task) {
      try {
        task();
      } catch (const std::exception &e) {
        LOG_WARN("clipboard worker: task failed: %s", e.what());
      } catch (...) {
        LOG_WARN("clipboard worker: task failed with unknown exception");
      }
    }
  }
}