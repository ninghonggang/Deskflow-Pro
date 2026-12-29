/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Log.h"
#include "deskflow/Clipboard.h"
#include "deskflow/IClipboard.h"
#include "deskflow/clipboard/ClipboardMarshalling.h"
#include "deskflow/clipboard/ClipboardOwnership.h"
#include "deskflow/ipc/MeshOutboundClipboardRelay.h"

#include <QString>

namespace deskflow::clipboard {

namespace {

void clearFileOfferFields(ServerClipboardSlot &slot)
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

} // namespace

bool ClipboardOrchestrator::onClipboardContentChanged(const BaseClientProxy *sender, ClipboardID id, uint32_t seqNum)
{
  if (!m_host.clipboardEnabled() || m_host.maximumClipboardSizeKb() == 0) {
    return false;
  }

  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  if (m_host.clientName(sender) != slot.clipboardOwner) {
    LOG_INFO(
        "ignored computer \"%s\" update of clipboard %d (not the owner)", m_host.clientName(sender).c_str(),
        static_cast<int>(id)
    );
    return false;
  }

  if (seqNum < slot.clipboardSeqNum) {
    LOG_INFO(
        "ignored computer \"%s\" update of clipboard %d (mis-sequenced)", m_host.clientName(sender).c_str(),
        static_cast<int>(id)
    );
    return false;
  }

  if (sender == m_host.primaryClientProxy()) {
    if (slot.pathResolution == ClipboardPathResolution::NeedsResolution) {
      std::vector<std::string> paths;
      if (m_host.primaryGetClipboardFilePaths(id, paths) && tryHandlePrimaryFileOffer(id, seqNum, paths)) {
        slot.pathResolution = ClipboardPathResolution::Ready;
        slot.ownershipOrigin = ClipboardOwnershipOrigin::LocalUserCopy;
        return true;
      }
    }
    std::vector<std::string> paths;
    if (m_host.primaryGetClipboardFilePaths(id, paths)) {
      if (tryHandlePrimaryFileOffer(id, seqNum, paths)) {
        return true;
      }
    }
    Clipboard probe;
    if (m_host.primaryGetClipboard(id, &probe)) {
      const std::string probeData = probe.marshall();
      if (!clipboardMarshalledWithoutFiles(probeData)) {
        LOG_DEBUG(
            "computer \"%s\" clipboard %d has files but path read failed; marked NeedsResolution (delayed rendering)",
            m_host.clientName(sender).c_str(), static_cast<int>(id)
        );
        slot.pathResolution = ClipboardPathResolution::NeedsResolution;
        if (seqNum >= slot.clipboardSeqNum) {
          slot.clipboardSeqNum = seqNum;
        }
        return false;
      }
    }
  }

  Clipboard clipboard;
  if (!m_host.peerGetClipboard(sender, id, &clipboard)) {
    LOG_DEBUG(
        "ignored computer \"%s\" update of clipboard %d (refused or unsupported)", m_host.clientName(sender).c_str(),
        static_cast<int>(id)
    );
    m_host.sendIpc(QStringLiteral("clipboardPreparingCancelled"));
    return false;
  }

  std::string data = clipboard.marshall();
  const size_t limitBytes = m_host.maximumClipboardSizeKb() * 1024;
  if (data.size() > limitBytes) {
    const auto size = IClipboard::formatSize(data.size());
    const auto limit = IClipboard::formatSize(limitBytes);
    LOG_WARN("not sending clipboard data, size: %s, limit: %s", size.constData(), limit.constData());
    m_host.sendIpc(
        QStringLiteral("clipboardOverLimit"),
        QStringLiteral("%1,%2").arg(static_cast<qint64>(data.size())).arg(static_cast<qint64>(limitBytes))
    );
    m_host.sendIpc(QStringLiteral("clipboardPreparingCancelled"));
    return false;
  }

  if (data == slot.clipboardData) {
    LOG_DEBUG("ignored computer \"%s\" update of clipboard %d (unchanged)", slot.clipboardOwner.c_str(), static_cast<int>(id));
    m_host.sendIpc(QStringLiteral("clipboardPreparingCancelled"));
    return true;
  }

  LOG_INFO("computer \"%s\" updated clipboard %d", slot.clipboardOwner.c_str(), static_cast<int>(id));
  Clipboard::copy(&slot.clipboard, &clipboard);
  slot.clipboardData = data;
  m_host.applyEagerLanesFromClipboard(id, clipboard);
  const bool newPayloadHasFileList =
      IClipboard::findFormatInPayload(data, IClipboard::Format::FileList) == IClipboard::FormatPresence::Present;
  // Image/text eager updates must not drop an active lazy file offer (e.g. copy file then screenshot).
  if (data.size() <= 4 || newPayloadHasFileList) {
    slot.fileOfferActive = false;
    slot.fileOfferMeshOutboundRelay = false;
    slot.fileOfferDescriptor.clear();
    slot.fileOfferManifest = {};
    slot.fileOfferPaths.clear();
    slot.fileOfferItemNames.clear();
    slot.fileOfferSentTo = nullptr;
    slot.fileOfferSentSeq = 0;
  }

  if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveClipboardId() == id) {
    m_host.notifyClipboardFailed(
        QString::fromStdString(slot.clipboardOwner), "receiving", "superseded"
    );
    m_host.failPrimaryReceive();
  }
  m_host.stopAllFileSenders("superseded");

  m_host.markClipboardDirtyExceptSender(sender, id);
  if (data.size() <= 4 || newPayloadHasFileList) {
    m_host.clearPrimaryFilePromise();
  }
  m_host.primaryMirrorClipboard(id, clipboard);
  slot.clipboardSeqNum = seqNum;
  slot.ownershipOrigin = ClipboardOwnershipOrigin::LocalUserCopy;
  if (sender == m_host.primaryClientProxy()) {
    meshRelayPrimaryEagerClipboardFromJoiner(id, seqNum, data);
  }
  return true;
}

void ClipboardOrchestrator::tryResolvePrimaryDelayedFilePaths(ClipboardID id)
{
  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  if (slot.pathResolution != ClipboardPathResolution::NeedsResolution) {
    return;
  }
  std::vector<std::string> paths;
  if (!m_host.primaryGetClipboardFilePaths(id, paths)) {
    return;
  }
  if (!tryHandlePrimaryFileOffer(id, slot.clipboardSeqNum, paths)) {
    return;
  }
  slot.pathResolution = ClipboardPathResolution::Ready;
}

} // namespace deskflow::clipboard