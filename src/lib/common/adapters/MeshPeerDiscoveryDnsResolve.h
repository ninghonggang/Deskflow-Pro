/*
 * Deskflow-Pro — blocking hostname→IPv4 for mesh UDP discovery (worker thread only).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QHostAddress>
#include <QStringList>

namespace deskflow::common::adapters {

/** Blocking QHostInfo::fromName per name; call only from a background thread. */
[[nodiscard]] QList<QHostAddress> resolveIpv4ForHostnames(const QStringList &hostnames);

} // namespace deskflow::common::adapters