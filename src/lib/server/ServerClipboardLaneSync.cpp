/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/Server.h"

#include "base/Log.h"
#include "server/ClientProxy1_6.h"
#include "server/PrimaryClient.h"

#include "deskflow/clipboard/BarrierClipboardImageSync.h"
#include "deskflow/clipboard/BarrierClipboardTextSync.h"

void Server::resetClipboardLaneSyncIfActiveChanged()
{
  const std::string activeName = m_active != nullptr ? getName(m_active) : std::string();
  if (activeName == m_clipboardLaneSyncActiveName) {
    return;
  }
  m_clipboardLaneSyncActiveName = activeName;
  m_syncedTextSeq.fill(0);
  m_syncedImageSeq.fill(0);
  m_syncedFileSeq.fill(0);
  LOG_DEBUG(
      "clipboard lane sync: active screen is \"%s\", re-push lanes on next sync", activeName.c_str()
  );
}

void Server::syncPrimaryClipboardOsMirror()
{
  const std::string primaryName = getName(m_primaryClient);
  if (m_active != m_primaryClient) {
    return;
  }
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    const auto &slotEntity = m_clipboardSlots.slot(id);
    if (slotEntity.m_clipboardOwner == primaryName || slotEntity.m_clipboardOwner.empty()) {
      continue;
    }
    if (!slotEntity.m_text.m_marshalledData.empty() && slotEntity.m_text.m_clipboard.open(0)) {
      m_primaryClient->setClipboard(id, &slotEntity.m_text.m_clipboard);
      slotEntity.m_text.m_clipboard.close();
    } else if (!slotEntity.m_image.m_marshalledData.empty() && slotEntity.m_image.m_clipboard.open(0)) {
      m_primaryClient->setClipboard(id, &slotEntity.m_image.m_clipboard);
      slotEntity.m_image.m_clipboard.close();
    }
  }
}

void Server::syncTextClipboardLanes()
{
  const auto maxKb = static_cast<std::size_t>(m_maximumClipboardSize);
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    const auto &slotEntity = m_clipboardSlots.slot(id);
    if (slotEntity.m_text.m_seqNum == m_syncedTextSeq[id]) {
      continue;
    }
    const uint32_t wireSeq = slotEntity.m_barrier.m_seqNum;
    if (wireSeq != 0) {
      if (auto *proxy = dynamic_cast<ClientProxy1_6 *>(m_active)) {
        proxy->setClipboardWithWireSeq(id, &slotEntity.m_text.m_clipboard, wireSeq);
      } else {
        m_active->setClipboard(id, &slotEntity.m_text.m_clipboard);
      }
    } else {
      deskflow::clipboard::defaultNonFileClipboardSync().pushToActive(
          m_active, id, slotEntity.m_text.m_clipboard, maxKb
      );
    }
    m_syncedTextSeq[id] = slotEntity.m_text.m_seqNum;
  }
}

void Server::syncImageClipboardLanes()
{
  const auto maxKb = static_cast<std::size_t>(m_maximumClipboardSize);
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    const auto &slotEntity = m_clipboardSlots.slot(id);
    if (slotEntity.m_image.m_seqNum == m_syncedImageSeq[id]) {
      continue;
    }
    const uint32_t wireSeq = slotEntity.m_barrier.m_seqNum;
    if (wireSeq != 0) {
      if (auto *proxy = dynamic_cast<ClientProxy1_6 *>(m_active)) {
        proxy->setClipboardWithWireSeq(id, &slotEntity.m_image.m_clipboard, wireSeq);
      } else {
        m_active->setClipboard(id, &slotEntity.m_image.m_clipboard);
      }
    } else {
      deskflow::clipboard::defaultClipboardImageSync().pushToActive(
          m_active, id, slotEntity.m_image.m_clipboard, maxKb
      );
    }
    m_syncedImageSeq[id] = slotEntity.m_image.m_seqNum;
  }
}

void Server::syncFileOfferClipboardLanes()
{
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    const auto &slotEntity = m_clipboardSlots.slot(id);
    if (!slotEntity.m_file.m_offer.m_active) {
      continue;
    }
    m_clipboardOrchestrator.syncClipboardFileOffer(id);
    m_syncedFileSeq[id] = slotEntity.m_file.m_seqNum;
  }
}

void Server::syncFileOfferLanesToActive()
{
  for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
    m_clipboardOrchestrator.tryResolvePrimaryDelayedFilePaths(id);
  }
  syncFileOfferClipboardLanes();
}

void Server::syncClipboards()
{
  resetClipboardLaneSyncIfActiveChanged();

  if (m_primaryClipboardStale) {
    m_primaryClipboardStale = false;
    for (ClipboardID id = 0; id < kClipboardEnd; ++id) {
      const auto &clipboard = m_clipboardSlots.slot(id);
      if (clipboard.m_clipboardOwner == getName(m_primaryClient)) {
        onClipboardChanged(m_primaryClient, id, clipboard.m_barrier.m_seqNum);
      }
    }
  }

  syncPrimaryClipboardOsMirror();
  syncTextClipboardLanes();
  syncImageClipboardLanes();
  syncFileOfferLanesToActive();
}