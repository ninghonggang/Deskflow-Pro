/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboardFileAdapter.h"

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

bool MSWindowsClipboardFileAdapter::setFilePromise(const std::vector<std::string> &itemNames, FilePromiseFetch fetch)
{
  return m_owner != nullptr && m_owner->fileClipSetPromise(itemNames, std::move(fetch));
}

void MSWindowsClipboardFileAdapter::clearFilePromise()
{
  if (m_owner != nullptr) {
    m_owner->fileClipClearPromise();
  }
}

} // namespace deskflow::clipboard