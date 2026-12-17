/*
 * Deskflow-Pro — kMsgDScreenCatalog / kMsgCScreenCatalogAck codec
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenCatalogEntry.h"

#include <QVector>

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

class ScreenCatalogCodec
{
public:
  static void writeCatalog(deskflow::IStream *stream, const QVector<ScreenCatalogEntry> &entries);
  [[nodiscard]] static bool readCatalog(deskflow::IStream *stream, QVector<ScreenCatalogEntry> &outEntries);
  /** Reads count + entries when the `DSCA` code was already consumed. */
  [[nodiscard]] static bool readCatalogPayload(deskflow::IStream *stream, QVector<ScreenCatalogEntry> &outEntries);

  static void writeAck(deskflow::IStream *stream, quint8 accepted);
  [[nodiscard]] static bool readAck(deskflow::IStream *stream, quint8 &accepted);
};

} // namespace deskflow::mesh