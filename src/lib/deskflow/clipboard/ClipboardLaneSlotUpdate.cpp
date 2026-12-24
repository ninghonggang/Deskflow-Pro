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
  }
  if (hasImage && marshalledPayloadHasImageLane(fullMarshalled)) {
    const std::string marshalled = imageLane.marshall();
    if (marshalled != entity.m_imageClipboardData) {
      entity.m_imageClipboardData = marshalled;
      Clipboard::copy(&entity.m_imageClipboard, &imageLane);
      ++entity.m_imageSeqNum;
    }
  }
}

uint32_t bumpFileClipboardSeq(ServerClipboardSlotEntity &entity)
{
  return ++entity.m_fileSeqNum;
}

} // namespace deskflow::clipboard