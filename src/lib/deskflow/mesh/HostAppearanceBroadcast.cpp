/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/mesh/HostAppearanceBroadcast.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

namespace deskflow::mesh {

void HostAppearanceBroadcast::writeAppearance(deskflow::IStream *stream, bool darkTheme)
{
  if (stream == nullptr) {
    return;
  }
  const uint8_t flag = darkTheme ? 1 : 0;
  ProtocolUtil::writef(stream, kMsgDHostAppearance, flag);
}

bool HostAppearanceBroadcast::readAppearance(deskflow::IStream *stream, bool &darkTheme)
{
  if (stream == nullptr) {
    return false;
  }
  uint8_t flag = 0;
  if (!ProtocolUtil::readf(stream, kMsgDHostAppearance, &flag)) {
    return false;
  }
  darkTheme = flag != 0;
  return true;
}

} // namespace deskflow::mesh