/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardWorker.h"

#include "base/Log.h"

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

bool MSWindowsClipboardWorker::postRetry(Task task, const uint32_t delayMs)
{
  if (!task) {
    return false;
  }
  post([delayMs, task = std::move(task)]() mutable {
    const DWORD wake = GetTickCount() + delayMs;
    while (GetTickCount() < wake) {
      Sleep(1);
    }
    task();
  });
  return true;
}

void MSWindowsClipboardWorker::run()
{
  const HRESULT oleResult = OleInitialize(nullptr);
  const bool oleInitialized = SUCCEEDED(oleResult);
  for (;;) {
    Task task;
    {
      std::unique_lock lock(m_mutex);
      m_cv.wait(lock, [this] { return m_stop || !m_queue.empty(); });
      if (m_stop && m_queue.empty()) {
        if (oleInitialized) {
          OleUninitialize();
        }
        return;
      }
      task = std::move(m_queue.front());
      m_queue.pop_front();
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