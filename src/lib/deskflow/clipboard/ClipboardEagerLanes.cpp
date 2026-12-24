/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/ClipboardEagerLanes.h"

#include "deskflow/Clipboard.h"

#include <array>

namespace deskflow::clipboard {

namespace {

constexpr IClipboard::Format kTextLaneFormats[] = {
    IClipboard::Format::Text, IClipboard::Format::HTML, IClipboard::Format::RTF,
};

constexpr IClipboard::Format kImageLaneFormats[] = {
    IClipboard::Format::Bitmap, IClipboard::Format::GIF,  IClipboard::Format::SVG,  IClipboard::Format::PNG,
    IClipboard::Format::JPEG,   IClipboard::Format::WebP, IClipboard::Format::TIFF,
};

bool fillLaneView(const IClipboard &source, Clipboard &lane, const IClipboard::Format *formats, std::size_t count)
{
  if (!source.open(0)) {
    return false;
  }
  const IClipboard::Time time = source.getTime();
  if (!lane.open(time)) {
    source.close();
    return false;
  }
  lane.empty();
  for (std::size_t i = 0; i < count; ++i) {
    const auto format = formats[i];
    if (source.has(format)) {
      lane.add(format, source.get(format));
    }
  }
  lane.close();
  source.close();
  return true;
}

bool laneHasAnyFormat(const std::string &marshalled, const IClipboard::Format *formats, std::size_t count)
{
  for (std::size_t i = 0; i < count; ++i) {
    if (IClipboard::findFormatInPayload(marshalled, formats[i]) == IClipboard::FormatPresence::Present) {
      return true;
    }
  }
  return false;
}

} // namespace

bool fillTextLaneView(const IClipboard &source, Clipboard &lane)
{
  return fillLaneView(source, lane, kTextLaneFormats, std::size(kTextLaneFormats));
}

bool fillImageLaneView(const IClipboard &source, Clipboard &lane)
{
  return fillLaneView(source, lane, kImageLaneFormats, std::size(kImageLaneFormats));
}

bool marshalledPayloadHasTextLane(const std::string &marshalled)
{
  return laneHasAnyFormat(marshalled, kTextLaneFormats, std::size(kTextLaneFormats));
}

bool marshalledPayloadHasImageLane(const std::string &marshalled)
{
  return laneHasAnyFormat(marshalled, kImageLaneFormats, std::size(kImageLaneFormats));
}

} // namespace deskflow::clipboard