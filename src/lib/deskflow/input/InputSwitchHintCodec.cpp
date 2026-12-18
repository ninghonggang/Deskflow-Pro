/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/input/InputSwitchHintCodec.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"

#include <string>

namespace deskflow::input {

void InputSwitchHintCodec::writeTargetScreen(deskflow::IStream *stream, const QString &targetScreenName)
{
  if (stream == nullptr) {
    return;
  }
  const std::string wire = targetScreenName.toStdString();
  ProtocolUtil::writef(stream, kMsgCInputSwitchHint, &wire);
}

bool InputSwitchHintCodec::readTargetScreen(deskflow::IStream *stream, QString &targetScreenNameOut)
{
  if (stream == nullptr) {
    return false;
  }
  std::string screen;
  if (!ProtocolUtil::readf(stream, kMsgCInputSwitchHint, &screen)) {
    return false;
  }
  targetScreenNameOut = QString::fromStdString(screen);
  return !targetScreenNameOut.isEmpty();
}

} // namespace deskflow::input