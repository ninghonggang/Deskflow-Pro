/*
 * Deskflow-Pro — @ref ILayoutPeerInference via @ref SettingsLayoutStore
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/layout/ILayoutPeerInference.h"

namespace deskflow::common::adapters {

class SettingsLayoutPeerInference final : public deskflow::layout::ILayoutPeerInference
{
public:
  [[nodiscard]] QString inferPeerScreenName(const QString &localScreenName) const override;
};

[[nodiscard]] const deskflow::layout::ILayoutPeerInference &layoutPeerInference();

} // namespace deskflow::common::adapters