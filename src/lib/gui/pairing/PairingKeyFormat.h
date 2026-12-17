/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::gui::pairing {

class PairingKeyFormat
{
public:
  static constexpr int kRawKeyBytes = 32;

  static QString normalizeUserKey(QString key);
  static QString formatForDisplay(const QString &normalizedKey);
  static bool isWellFormed(const QString &normalizedKey);
};

} // namespace deskflow::gui::pairing