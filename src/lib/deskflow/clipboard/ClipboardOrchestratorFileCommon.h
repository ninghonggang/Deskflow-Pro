/*
 * Deskflow-Pro — shared file-clipboard orchestration helpers.
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/ClipboardOrchestrator.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"
#include "deskflow/clipboard/ServerClipboardLanes.h"

#include <memory>
#include <string>
#include <vector>

namespace deskflow::clipboard::file_orchestrator {

inline std::vector<std::string> pickFilePathsForItem(const std::vector<std::string> &itemPaths, int itemIndex)
{
  if (itemIndex < 0) {
    return itemPaths;
  }
  if (static_cast<size_t>(itemIndex) < itemPaths.size()) {
    return {itemPaths[static_cast<size_t>(itemIndex)]};
  }
  return {};
}

inline void clearFileOfferFields(ServerClipboardSlot &slot)
{
  slot.fileOfferActive = false;
  slot.fileOfferMeshOutboundRelay = false;
  slot.fileOfferDescriptor.clear();
  slot.fileOfferManifest = {};
  slot.fileOfferPaths.clear();
  slot.fileOfferItemNames.clear();
  slot.fileOfferSentTo = nullptr;
  slot.fileOfferSentSeq = 0;
  slot.pathResolution = ClipboardPathResolution::Ready;
}

class OrchestratorPrimaryFilePromiseProvider final : public IFilePromiseProvider
{
public:
  OrchestratorPrimaryFilePromiseProvider(ClipboardOrchestrator &orchestrator, ClipboardID id, uint32_t seq)
      : m_orchestrator(orchestrator), m_id(id), m_seq(seq)
  {
  }

  void fetchAsync(int itemIndex, FetchDone done) override
  {
    m_orchestrator.enqueuePrimaryFileFetch(m_id, m_seq, itemIndex, std::move(done));
  }

private:
  ClipboardOrchestrator &m_orchestrator;
  ClipboardID m_id;
  uint32_t m_seq;
};

} // namespace deskflow::clipboard::file_orchestrator