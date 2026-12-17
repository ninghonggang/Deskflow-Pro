/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/SafeClipboardFilePort.h"

#include "base/Log.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"

namespace deskflow::clipboard {

SafeClipboardFilePort::SafeClipboardFilePort(std::unique_ptr<IClipboardFilePort> inner) : m_inner(std::move(inner))
{
  if (m_inner == nullptr) {
    m_inner = std::make_unique<NullClipboardFilePort>();
  }
}

CapabilitySet SafeClipboardFilePort::capabilities() const
{
  return m_inner->capabilities();
}

bool SafeClipboardFilePort::supports() const
{
  return m_inner->supports();
}

bool SafeClipboardFilePort::getFilePaths(ClipboardID id, std::vector<std::string> &paths) const
{
  if (!m_inner->supports()) {
    return false;
  }
  paths.clear();
  return m_inner->getFilePaths(id, paths);
}

bool SafeClipboardFilePort::setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch)
{
  if (!hasAll(m_inner->capabilities(), kPlatformFilePromise)) {
    LOG_VERBOSE("clipboard file port: setFilePromise not advertised by module");
    return false;
  }
  const bool ok = m_inner->setFilePromise(itemNames, std::move(fetch));
  if (!ok) {
    LOG_WARN("clipboard file port: setFilePromise failed in platform module");
  }
  return ok;
}

void SafeClipboardFilePort::clearFilePromise()
{
  m_inner->clearFilePromise();
}

} // namespace deskflow::clipboard