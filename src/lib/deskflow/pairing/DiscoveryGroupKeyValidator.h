/*
 * Deskflow-Pro — optional group-key proof on UDP discovery (D-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QByteArray>
#include <QString>

namespace deskflow::pairing {

[[nodiscard]] QByteArray discoveryProofToken(const QString &groupKey, const QByteArray &nonce);
[[nodiscard]] bool discoveryProofMatches(const QString &groupKey, const QByteArray &nonce, const QByteArray &token);

} // namespace deskflow::pairing