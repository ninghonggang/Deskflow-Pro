/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardFileAdapter.h"

#include "deskflow/IPlatformComputer.h"
#include "deskflow/clipboard/NullClipboardFilePort.h"
#include "platform/MSWindowsClipboard.h"
#include "platform/MSWindowsComputer.h"

namespace deskflow::clipboard {

MSWindowsClipboardFileAdapter::MSWindowsClipboardFileAdapter(MSWindowsComputer *owner) : m_owner(owner)
{
}

bool MSWindowsClipboardFileAdapter::getFilePaths(ClipboardID id, std::vector<std::string> &paths) const
{
  return m_owner != nullptr && m_owner->fileClipGetPaths(id, paths);
}

bool MSWindowsClipboardFileAdapter::setFilePromise(
    const std::vector<std::string> &itemNames, std::shared_ptr<IFilePromiseProvider> provider
)
{
  return m_owner != nullptr && m_owner->fileClipSetPromise(itemNames, std::move(provider));
}

void MSWindowsClipboardFileAdapter::clearFilePromise()
{
  if (m_owner != nullptr) {
    m_owner->fileClipClearPromise();
  }
}

bool MSWindowsClipboardFileAdapter::promiseActive() const
{
  return m_owner != nullptr && m_owner->fileClipPromiseActive();
}

std::unique_ptr<IClipboardFilePort> createMSWindowsClipboardFilePort(IPlatformComputer *computer)
{
  auto *winComputer = dynamic_cast<MSWindowsComputer *>(computer);
  if (winComputer == nullptr) {
    return std::make_unique<NullClipboardFilePort>();
  }
  auto port = std::make_unique<MSWindowsClipboardFileAdapter>(winComputer);
  winComputer->attachFileClipAdapter(port.get());
  return port;
}

} // namespace deskflow::clipboard