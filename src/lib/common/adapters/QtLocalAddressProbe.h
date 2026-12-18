/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ILocalAddressProbe.h"

namespace deskflow::common::adapters {

class QtLocalAddressProbe final : public deskflow::mesh::ILocalAddressProbe
{
public:
  [[nodiscard]] bool isLocalHost(const QString &host) const override;
};

} // namespace deskflow::common::adapters