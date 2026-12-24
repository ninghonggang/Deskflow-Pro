/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardLaneSlotUpdate.h"

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardEagerLanes.h"

namespace deskflow::clipboard {

void applyEagerLanesFromClipboard(ServerClipboardSlotEntity &entity, const Clipboard &source)
{
  Clipboard textLane;
  Clipboard imageLane;
  const bool hasText = fillTextLaneView(source, textLane);
  const bool hasImage = fillImageLaneView(source, imageLane);

  const std::string fullMarshalled = source.marshall();
  if (hasText && marshalledPayloadHasTextLane(fullMarshalled)) {
    const std::string marshalled = textLane.marshall();
    if (marshalled != entity.m_textClipboardData) {
      entity.m_textClipboardData = marshalled;
      Clipboard::copy(&entity.m_textClipboard, &textLane);
      ++entity.m_textSeqNum;
    }
  } else if (!entity.m_textClipboardData.empty() || entity.m_textSeqNum != 0) {
    clearTextLane(entity);
  }
  if (hasImage && marshalledPayloadHasImageLane(fullMarshalled)) {
    const std::string marshalled = imageLane.marshall();
    if (marshalled != entity.m_imageClipboardData) {
      entity.m_imageClipboardData = marshalled;
      Clipboard::copy(&entity.m_imageClipboard, &imageLane);
      ++entity.m_imageSeqNum;
    }
  } else if (!entity.m_imageClipboardData.empty() || entity.m_imageSeqNum != 0) {
    clearImageLane(entity);
  }
}

void clearTextLane(ServerClipboardSlotEntity &entity)
{
  entity.m_textClipboardData.clear();
  if (entity.m_textClipboard.open(0)) {
    entity.m_textClipboard.empty();
    entity.m_textClipboard.close();
  }
  entity.m_textSeqNum = 0;
}

void clearImageLane(ServerClipboardSlotEntity &entity)
{
  entity.m_imageClipboardData.clear();
  if (entity.m_imageClipboard.open(0)) {
    entity.m_imageClipboard.empty();
    entity.m_imageClipboard.close();
  }
  entity.m_imageSeqNum = 0;
}

void clearEagerLanes(ServerClipboardSlotEntity &entity)
{
  clearTextLane(entity);
  clearImageLane(entity);
}

uint32_t bumpFileClipboardSeq(ServerClipboardSlotEntity &entity)
{
  return ++entity.m_fileSeqNum;
}

} // namespace deskflow::clipboard