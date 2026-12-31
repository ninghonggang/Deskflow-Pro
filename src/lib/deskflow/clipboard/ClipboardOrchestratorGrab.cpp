/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardOrchestrator.h"

#include "base/Log.h"
#include "deskflow/clipboard/IClipboardEchoPolicy.h"
#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardOwnership.h"

#include <QString>

namespace deskflow::clipboard {

bool ClipboardOrchestrator::onClipboardGrabbed(BaseClientProxy *grabber, ClipboardID id, uint32_t seqNum)
{
  if (!m_host.clipboardEnabled() || m_host.maximumClipboardSizeKb() == 0) {
    return false;
  }
  if (grabber == m_host.primaryClientProxy() && m_host.clipboardEchoPolicy().shouldSuppressGrab(id)) {
    LOG_DEBUG("clipboard echo suppressed id=%d", static_cast<int>(id));
    return false;
  }
  if (!m_host.knowsClient(grabber)) {
    return false;
  }

  ServerClipboardSlot slot = m_host.clipboardSlot(id);
  BaseClientProxy *const primary = m_host.primaryClientProxy();
  const std::string primaryName = m_host.primaryClientName();
  if (slot.clipboardOwner == primaryName &&
      shouldIgnoreFileOfferEchoGrab(
          grabber, primary, slot.fileOfferSentTo, slot.fileOfferActive, slot.fileOfferSentSeq, slot.fileSeqNum, seqNum,
          slot.ownershipOrigin
      )) {
    LOG_DEBUG(
        "ignored computer \"%s\" echo grab of clipboard %d (remote file offer still authoritative)",
        m_host.clientName(grabber).c_str(), static_cast<int>(id)
    );
    return false;
  }
  const bool wasOwner = slot.clipboardOwner == m_host.clientName(grabber);
  if (grabber == primary && wasOwner && seqNum <= slot.clipboardSeqNum) {
    LOG_DEBUG(
        "ignored computer \"%s\" duplicate grab of clipboard %d", m_host.clientName(grabber).c_str(),
        static_cast<int>(id)
    );
    return false;
  }
  if (grabber != primary && wasOwner && seqNum < slot.clipboardSeqNum) {
    LOG_DEBUG(
        "ignored computer \"%s\" grab of clipboard %d", m_host.clientName(grabber).c_str(), static_cast<int>(id)
    );
    return false;
  }
  // Windows sends bursty re-grabs on the same inbound client connection; coalesce only
  // for remote peers (never the local primary — that path must still resync after grab).
  if (wasOwner && grabber != primary) {
    if (seqNum <= slot.clipboardSeqNum) {
      LOG_DEBUG(
          "ignored computer \"%s\" duplicate grab of clipboard %d", m_host.clientName(grabber).c_str(),
          static_cast<int>(id)
      );
      return false;
    }
    slot.clipboardSeqNum = seqNum;
    LOG_DEBUG(
        "coalesced computer \"%s\" re-grab of clipboard %d seq=%u (awaiting payload)", m_host.clientName(grabber).c_str(),
        static_cast<int>(id), seqNum
    );
    return false;
  }

  if (grabber == primary) {
    m_host.clipboardEchoPolicy().noteLocalGrab(id);
  }

  LOG_DEBUG(
      "computer \"%s\" grabbed clipboard %d from \"%s\"", m_host.clientName(grabber).c_str(), static_cast<int>(id),
      slot.clipboardOwner.c_str()
  );
  const QString previousOwner = QString::fromStdString(slot.clipboardOwner);
  slot.clipboardOwner = m_host.clientName(grabber);
  slot.clipboardSeqNum = seqNum;

  if (slot.clipboard.open(0)) {
    slot.clipboard.empty();
    slot.clipboard.close();
  }
  slot.clipboardData = slot.clipboard.marshall();
  m_host.applyEagerLanesFromClipboard(id, slot.clipboard);
  const QString newOwner = QString::fromStdString(m_host.clientName(grabber));
  const bool ownerChanged = previousOwner != newOwner;

  if (ownerChanged) {
    slot.fileOfferActive = false;
    slot.fileOfferMeshOutboundRelay = false;
    slot.fileOfferDescriptor.clear();
    slot.fileOfferManifest = {};
    slot.fileOfferPaths.clear();
    slot.fileOfferItemNames.clear();
    slot.fileOfferSentTo = nullptr;
    slot.fileOfferSentSeq = 0;
    slot.ownershipOrigin = ClipboardOwnershipOrigin::Unknown;
    slot.pathResolution = ClipboardPathResolution::Ready;
    if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveClipboardId() == id) {
      m_host.notifyClipboardFailed(previousOwner, "receiving", "superseded");
    }
    m_host.stopAllFileSenders("superseded");
    if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveClipboardId() == id) {
      m_host.failPrimaryReceive();
    }
  } else if (m_host.primaryReceiver() != nullptr && m_host.primaryReceiveClipboardId() == id) {
    if (seqNum != m_host.primaryReceiveSeq()) {
      m_host.notifyClipboardFailed(previousOwner, "receiving", "superseded");
      m_host.failPrimaryReceive();
      m_host.stopAllFileSenders("superseded");
    }
  }

  const auto [promiseId, promiseSeq] = m_host.primaryPromiseContext();
  if (ownerChanged && promiseId == id) {
    m_host.clearPrimaryPromiseContext(id);
  } else if (promiseId == id && promiseSeq != seqNum) {
    m_host.clearPrimaryPromiseContext(id);
  }

  if (grabber == m_host.primaryClientProxy()) {
    m_host.resyncPrimaryClipboardAfterGrab(id, seqNum);
  }

  slot.ownershipOrigin =
      (grabber == primary) ? ClipboardOwnershipOrigin::LocalUserCopy : ClipboardOwnershipOrigin::RemoteGrab;

  m_host.propagateClipboardGrabOwnership(grabber, id, seqNum);

  if (m_host.markPrimaryClipboardStaleIfGrabbedWhileInactive(grabber)) {
    LOG_DEBUG("clipboard grabbed while active computer was changed, resending clipboard data");
    m_host.syncClipboardsToActive();
  }

  return true;
}

} // namespace deskflow::clipboard