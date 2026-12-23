/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/LayoutBroadcastService.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

#include <string>

namespace deskflow::mesh {

void LayoutBroadcastService::writeRevision(
    deskflow::IStream *stream, const ScreenLayout &layout, const QString &jsonPayload
)
{
  const uint32_t revisionLow = static_cast<uint32_t>(layout.revision & 0xffffffffu);
  const std::string json = jsonPayload.toStdString();
  ProtocolUtil::writef(stream, kMsgDLayoutRevision, revisionLow, &json);
}

bool LayoutBroadcastService::readRevision(
    deskflow::IStream *stream, quint64 &revisionOut, QString &jsonPayloadOut
)
{
  uint32_t revisionLow = 0;
  std::string json;
  // Caller has already consumed the 4-byte message code.
  if (!ProtocolUtil::readf(stream, kMsgDLayoutRevision + 4, &revisionLow, &json)) {
    return false;
  }
  revisionOut = revisionLow;
  jsonPayloadOut = QString::fromStdString(json);
  return true;
}

void LayoutBroadcastService::writeLayoutPull(deskflow::IStream *stream, quint32 requestedRevision)
{
  ProtocolUtil::writef(stream, kMsgCLayoutPull, requestedRevision);
}

void LayoutBroadcastService::writeLayoutOffer(deskflow::IStream *stream, const QString &jsonPayload)
{
  const std::string json = jsonPayload.toStdString();
  ProtocolUtil::writef(stream, kMsgCLayoutOffer, &json);
}

bool LayoutBroadcastService::readLayoutOffer(deskflow::IStream *stream, QString &jsonPayloadOut)
{
  std::string json;
  if (!ProtocolUtil::readf(stream, kMsgCLayoutOffer, &json)) {
    return false;
  }
  jsonPayloadOut = QString::fromStdString(json);
  return true;
}

} // namespace deskflow::mesh