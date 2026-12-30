/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/transport/ClipboardDataPortCodec.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

namespace deskflow::clipboard::transport {

void writeServerDataPort(deskflow::IStream *stream, int port)
{
  if (stream == nullptr) {
    return;
  }
  ProtocolUtil::writef(stream, kMsgCDataPort, static_cast<int16_t>(port));
}

} // namespace deskflow::clipboard::transport