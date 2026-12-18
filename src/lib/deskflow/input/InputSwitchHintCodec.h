/*
 * Deskflow-Pro — M3 INSW wire codec (input domain)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Event.h"

#include <QString>
#include <string>

namespace deskflow {
class IStream;
}

namespace deskflow::input {

class InputSwitchHintEventData final : public EventData
{
public:
  explicit InputSwitchHintEventData(std::string targetScreen) : m_targetScreen(std::move(targetScreen)) {}
  ~InputSwitchHintEventData() override = default;

  std::string m_targetScreen;
};

class InputSwitchHintCodec
{
public:
  static void writeTargetScreen(deskflow::IStream *stream, const QString &targetScreenName);
  [[nodiscard]] static bool readTargetScreen(deskflow::IStream *stream, QString &targetScreenNameOut);
};

} // namespace deskflow::input