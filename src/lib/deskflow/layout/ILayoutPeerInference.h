/*
 * Deskflow-Pro — infer peer screen name from authority layout (layout domain port, MB-L/M-2)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::layout {

/** First non-local computer name in stored layout, if any. */
class ILayoutPeerInference
{
public:
  virtual ~ILayoutPeerInference() = default;
  [[nodiscard]] virtual QString inferPeerScreenName(const QString &localScreenName) const = 0;
};

} // namespace deskflow::layout