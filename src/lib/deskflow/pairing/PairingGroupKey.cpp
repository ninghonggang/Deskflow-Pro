/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/pairing/PairingGroupKey.h"

#include "common/Settings.h"

namespace deskflow::pairing {

QString normalizedGroupKeyFromSettings()
{
  return Settings::value(Settings::Pairing::GroupKey).toString().trimmed();
}

bool hasConfiguredGroupKey()
{
  return !normalizedGroupKeyFromSettings().isEmpty();
}

} // namespace deskflow::pairing