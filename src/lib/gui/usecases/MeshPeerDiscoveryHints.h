/*
 * Deskflow-Pro — UDP discovery hint address parsing (no GUI-thread DNS).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QHostAddress>
#include <QStringList>

namespace deskflow::gui::usecases {

/** Split comma-separated host tokens (trimmed, non-empty). */
QStringList splitHostHintTokens(const QString &hostsField);

/**
 * IPv4 literals only — never calls QHostInfo. Use on the GUI thread.
 */
QList<QHostAddress> literalIpv4HintsFromHostTokens(const QStringList &hostTokens);

/** Hostname tokens that are not parseable as IPv4 literals (may need DNS on a worker thread). */
QStringList hostnamesNeedingDnsFromHostTokens(const QStringList &hostTokens);

} // namespace deskflow::gui::usecases