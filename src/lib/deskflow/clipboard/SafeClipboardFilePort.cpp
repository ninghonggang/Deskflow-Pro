/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/SafeClipboardFilePort.h"

#include "base/Log.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"

#include <stdexcept>

namespace deskflow::clipboard {

SafeClipboardFilePort::SafeClipboardFilePort(std::unique_ptr<IClipboardFilePort> inner) : m_inner(std::move(inner))
{
  if (m_inner == nullptr) {
    m_inner = std::make_unique<NullClipboardFilePort>();
  }
}

CapabilitySet SafeClipboardFilePort::capabilities() const
{
  try {
    return m_inner->capabilities();
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: capabilities() threw: %s", e.what());
    return 0;
  } catch (...) {
    LOG_ERR("clipboard file port: capabilities() threw unknown exception");
    return 0;
  }
}

bool SafeClipboardFilePort::supports() const
{
  try {
    return m_inner->supports();
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: supports() threw: %s", e.what());
    return false;
  } catch (...) {
    LOG_WARN("clipboard file port: supports() threw unknown exception");
    return false;
  }
}

bool SafeClipboardFilePort::getFilePaths(ClipboardID id, std::vector<std::string> &paths) const
{
  try {
    if (!m_inner->supports()) {
      return false;
    }
    paths.clear();
    return m_inner->getFilePaths(id, paths);
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: getFilePaths threw: %s", e.what());
    paths.clear();
    return false;
  } catch (...) {
    LOG_WARN("clipboard file port: getFilePaths threw unknown exception");
    paths.clear();
    return false;
  }
}

bool SafeClipboardFilePort::setFilePromise(
    const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
)
{
  try {
    if (!hasAll(m_inner->capabilities(), kPlatformFilePromise)) {
      LOG_VERBOSE("clipboard file port: setFilePromise not advertised by module");
      return false;
    }
    return m_inner->setFilePromise(itemNames, std::move(provider));
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: setFilePromise threw: %s", e.what());
    return false;
  } catch (...) {
    LOG_WARN("clipboard file port: setFilePromise threw unknown exception");
    return false;
  }
}

void SafeClipboardFilePort::clearFilePromise()
{
  try {
    m_inner->clearFilePromise();
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: clearFilePromise threw: %s", e.what());
  } catch (...) {
    LOG_WARN("clipboard file port: clearFilePromise threw unknown exception");
  }
}

bool SafeClipboardFilePort::promiseActive() const
{
  try {
    return m_inner->promiseActive();
  } catch (const std::exception &e) {
    LOG_ERR("clipboard file port: promiseActive threw: %s", e.what());
    return false;
  } catch (...) {
    LOG_ERR("clipboard file port: promiseActive threw unknown exception");
    return false;
  }
}

} // namespace deskflow::clipboard