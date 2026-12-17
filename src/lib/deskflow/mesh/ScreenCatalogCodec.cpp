/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/ScreenCatalogCodec.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

#include <string>

namespace deskflow::mesh {

namespace {

constexpr const char *kCatalogEntryFmt = "%s%4i%4i%4i%4i%1i";

} // namespace

void ScreenCatalogCodec::writeCatalog(deskflow::IStream *stream, const QVector<ScreenCatalogEntry> &entries)
{
  const uint32_t count = static_cast<uint32_t>(qBound(0, entries.size(), 0x7fff));
  ProtocolUtil::writef(stream, kMsgDScreenCatalog, count);
  for (uint32_t i = 0; i < count; ++i) {
    const auto &e = entries.at(static_cast<int>(i));
    const std::string stableId = e.stableId.toStdString();
    ProtocolUtil::writef(
        stream, kCatalogEntryFmt, &stableId, static_cast<uint32_t>(e.x), static_cast<uint32_t>(e.y),
        static_cast<uint32_t>(e.w), static_cast<uint32_t>(e.h), static_cast<uint32_t>(e.flags)
    );
  }
}

namespace {

bool readCatalogEntries(deskflow::IStream *stream, QVector<ScreenCatalogEntry> &outEntries, uint16_t count)
{
  outEntries.clear();
  outEntries.reserve(count);
  for (uint16_t i = 0; i < count; ++i) {
    ScreenCatalogEntry entry;
    uint8_t flags = 0;
    std::string stableId;
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t w = 0;
    uint32_t h = 0;
    if (!ProtocolUtil::readf(stream, kCatalogEntryFmt, &stableId, &x, &y, &w, &h, &flags)) {
      return false;
    }
    entry.stableId = QString::fromStdString(stableId);
    entry.x = static_cast<qint32>(x);
    entry.y = static_cast<qint32>(y);
    entry.w = static_cast<qint32>(w);
    entry.h = static_cast<qint32>(h);
    entry.flags = flags;
    outEntries.append(entry);
  }
  return true;
}

} // namespace

bool ScreenCatalogCodec::readCatalogPayload(deskflow::IStream *stream, QVector<ScreenCatalogEntry> &outEntries)
{
  uint16_t count = 0;
  if (!ProtocolUtil::readf(stream, "%2i", &count)) {
    return false;
  }
  return readCatalogEntries(stream, outEntries, count);
}

bool ScreenCatalogCodec::readCatalog(deskflow::IStream *stream, QVector<ScreenCatalogEntry> &outEntries)
{
  uint16_t count = 0;
  if (!ProtocolUtil::readf(stream, kMsgDScreenCatalog, &count)) {
    return false;
  }
  return readCatalogEntries(stream, outEntries, count);
}

void ScreenCatalogCodec::writeAck(deskflow::IStream *stream, quint8 accepted)
{
  ProtocolUtil::writef(stream, kMsgCScreenCatalogAck, static_cast<uint32_t>(accepted));
}

bool ScreenCatalogCodec::readAck(deskflow::IStream *stream, quint8 &accepted)
{
  uint8_t value = 0;
  if (!ProtocolUtil::readf(stream, kMsgCScreenCatalogAck, &value)) {
    return false;
  }
  accepted = value;
  return true;
}

} // namespace deskflow::mesh