/*
 * Deskflow-Pro — layout revision wire helpers (W-02 transport adapter)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

class LayoutBroadcastService
{
public:
  static void writeRevision(deskflow::IStream *stream, const ScreenLayout &layout, const QString &jsonPayload);
  [[nodiscard]] static bool readRevision(
      deskflow::IStream *stream, quint64 &revisionOut, QString &jsonPayloadOut
  );
  static void writeLayoutPull(deskflow::IStream *stream, quint32 requestedRevision);
  static void writeLayoutOffer(deskflow::IStream *stream, const QString &jsonPayload);
  [[nodiscard]] static bool readLayoutOffer(deskflow::IStream *stream, QString &jsonPayloadOut);
};

} // namespace deskflow::mesh