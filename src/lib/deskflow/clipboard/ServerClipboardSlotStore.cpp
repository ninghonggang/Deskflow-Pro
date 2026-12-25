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
      entity.m_barrier.m_clipboard,
      entity.m_barrier.m_marshalledData,
      entity.m_text.m_clipboard,
      entity.m_image.m_clipboard,
      entity.m_clipboardOwner,
      entity.m_barrier.m_seqNum,
      entity.m_file.m_seqNum,
      entity.m_file.m_offer.m_active,
      entity.m_file.m_offer.m_meshOutboundRelay,
      entity.m_file.m_offer.m_descriptor,
      entity.m_file.m_offer.m_manifest,
      entity.m_file.m_offer.m_paths,
      entity.m_file.m_offer.m_itemNames,
      entity.m_file.m_offerSentTo,
      entity.m_file.m_offerSentSeq,
      entity.m_ownershipOrigin,
      entity.m_pathResolution,
  };
}

void ServerClipboardSlotStore::clearFileOffer(ClipboardID id)
{
  ServerClipboardSlotEntity &entity = slot(id);
  entity.m_file.m_offer = ClipboardFileOffer{};
  entity.m_file.m_offerSentTo = nullptr;
  entity.m_file.m_offerSentSeq = 0;
  entity.m_pathResolution = ClipboardPathResolution::Ready;
}

} // namespace deskflow::clipboard