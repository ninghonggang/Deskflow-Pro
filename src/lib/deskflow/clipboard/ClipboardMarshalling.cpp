/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardMarshalling.h"

#include "deskflow/IClipboard.h"

namespace deskflow::clipboard {

bool clipboardMarshalledWithoutFiles(const std::string &data)
{
  if (data.size() <= 4) {
    return false;
  }
  return IClipboard::findFormatInPayload(data, IClipboard::Format::FileList) != IClipboard::FormatPresence::Present;
}

std::vector<std::string> topLevelItemNames(const deskflow::filedrag::Manifest &manifest)
{
  std::vector<std::string> names;
  for (const auto &entry : manifest.entries) {
    if (entry.path.find('/') == std::string::npos) {
      names.push_back(entry.path);
    }
  }
  return names;
}

} // namespace deskflow::clipboard