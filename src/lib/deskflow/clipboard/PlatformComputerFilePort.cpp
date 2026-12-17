/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/PlatformComputerFilePort.h"

namespace deskflow::clipboard {

PlatformComputerFilePort::PlatformComputerFilePort(IPlatformComputer *computer, CapabilitySet platformCaps)
    : m_computer(computer),
      m_platformCaps(platformCaps)
{
}

bool PlatformComputerFilePort::getFilePaths(ClipboardID id, std::vector<std::string> &paths) const
{
  if (m_computer == nullptr || !hasAll(m_platformCaps, kPlatformFileRead)) {
    return false;
  }
  return m_computer->getClipboardFilePaths(id, paths);
}

bool PlatformComputerFilePort::setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch)
{
  if (m_computer == nullptr || !hasAll(m_platformCaps, kPlatformFilePromise)) {
    return false;
  }
  IPlatformComputer::FilePromiseFetch legacy = fetch;
  return m_computer->setFilePromise(itemNames, std::move(legacy));
}

void PlatformComputerFilePort::clearFilePromise()
{
  if (m_computer != nullptr) {
    m_computer->clearFilePromise();
  }
}

} // namespace deskflow::clipboard