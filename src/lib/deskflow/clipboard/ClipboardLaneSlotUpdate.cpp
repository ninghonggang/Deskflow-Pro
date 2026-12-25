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
    if (marshalled != entity.m_text.m_marshalledData) {
      entity.m_text.m_marshalledData = marshalled;
      Clipboard::copy(&entity.m_text.m_clipboard, &textLane);
      ++entity.m_text.m_seqNum;
    }
  } else if (!entity.m_text.m_marshalledData.empty() || entity.m_text.m_seqNum != 0) {
    clearTextLane(entity);
  }
  if (hasImage && marshalledPayloadHasImageLane(fullMarshalled)) {
    const std::string marshalled = imageLane.marshall();
    if (marshalled != entity.m_image.m_marshalledData) {
      entity.m_image.m_marshalledData = marshalled;
      Clipboard::copy(&entity.m_image.m_clipboard, &imageLane);
      ++entity.m_image.m_seqNum;
    }
  } else if (!entity.m_image.m_marshalledData.empty() || entity.m_image.m_seqNum != 0) {
    clearImageLane(entity);
  }
}

void clearTextLane(ServerClipboardSlotEntity &entity)
{
  entity.m_text.m_marshalledData.clear();
  if (entity.m_text.m_clipboard.open(0)) {
    entity.m_text.m_clipboard.empty();
    entity.m_text.m_clipboard.close();
  }
  entity.m_text.m_seqNum = 0;
}

void clearImageLane(ServerClipboardSlotEntity &entity)
{
  entity.m_image.m_marshalledData.clear();
  if (entity.m_image.m_clipboard.open(0)) {
    entity.m_image.m_clipboard.empty();
    entity.m_image.m_clipboard.close();
  }
  entity.m_image.m_seqNum = 0;
}

void clearEagerLanes(ServerClipboardSlotEntity &entity)
{
  clearTextLane(entity);
  clearImageLane(entity);
}

uint32_t bumpFileClipboardSeq(ServerClipboardSlotEntity &entity)
{
  return ++entity.m_file.m_seqNum;
}

} // namespace deskflow::clipboard