/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ServerClipboardSlotStore.h"

namespace deskflow::clipboard {

ServerClipboardSlotEntity &ServerClipboardSlotStore::slot(ClipboardID id)
{
  return m_slots[id];
}

const ServerClipboardSlotEntity &ServerClipboardSlotStore::slot(ClipboardID id) const
{
  return m_slots[id];
}

ServerClipboardSlot ServerClipboardSlotStore::asMutableView(ServerClipboardSlotEntity &entity)
{
  return ServerClipboardSlot{
      entity.m_clipboard,
      entity.m_clipboardData,
      entity.m_textClipboard,
      entity.m_imageClipboard,
      entity.m_clipboardOwner,
      entity.m_clipboardSeqNum,
      entity.m_fileSeqNum,
      entity.m_fileOffer.m_active,
      entity.m_fileOffer.m_meshOutboundRelay,
      entity.m_fileOffer.m_descriptor,
      entity.m_fileOffer.m_manifest,
      entity.m_fileOffer.m_paths,
      entity.m_fileOffer.m_itemNames,
      entity.m_fileOfferSentTo,
      entity.m_fileOfferSentSeq,
      entity.m_ownershipOrigin,
      entity.m_pathResolution,
  };
}

void ServerClipboardSlotStore::clearFileOffer(ClipboardID id)
{
  ServerClipboardSlotEntity &entity = slot(id);
  entity.m_fileOffer = ClipboardFileOffer{};
  entity.m_fileOfferSentTo = nullptr;
  entity.m_fileOfferSentSeq = 0;
  entity.m_pathResolution = ClipboardPathResolution::Ready;
}

} // namespace deskflow::clipboard