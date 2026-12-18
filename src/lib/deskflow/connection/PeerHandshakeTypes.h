/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::connection {

enum class PeerHandshakeStep
{
  /** Extensions handled; proceed to ClientProxy version selection. */
  Complete,
  /** HelloBack received but mesh catalog not in stream yet; wait for more input. */
  AwaitMoreData,
};

struct PeerHandshakeExtensions
{
  PeerHandshakeStep step = PeerHandshakeStep::Complete;
  QString meshHostStableId;
};

} // namespace deskflow::connection