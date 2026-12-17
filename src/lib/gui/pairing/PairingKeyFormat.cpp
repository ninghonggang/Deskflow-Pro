/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "pairing/PairingKeyFormat.h"

#include <QStringView>

namespace deskflow::gui::pairing {

QString PairingKeyFormat::normalizeUserKey(QString key)
{
  key.remove(QChar::Space);
  key.remove(QLatin1Char('\t'));
  key.remove(QLatin1Char('\n'));
  return key.toUpper();
}

QString PairingKeyFormat::formatForDisplay(const QString &normalizedKey)
{
  QString out;
  out.reserve(normalizedKey.size() + normalizedKey.size() / 4);
  for (int i = 0; i < normalizedKey.size(); ++i) {
    if (i > 0 && i % 4 == 0) {
      out.append(QChar::Space);
    }
    out.append(normalizedKey.at(i));
  }
  return out;
}

bool PairingKeyFormat::isWellFormed(const QString &normalizedKey)
{
  if (normalizedKey.size() < 40) {
    return false;
  }
  for (const QChar c : normalizedKey) {
    if (!c.isLetterOrNumber() || (c.unicode() > 127)) {
      return false;
    }
  }
  return true;
}

} // namespace deskflow::gui::pairing