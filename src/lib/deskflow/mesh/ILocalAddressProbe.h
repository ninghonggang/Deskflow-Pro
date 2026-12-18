/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow::mesh {

class ILocalAddressProbe
{
public:
  virtual ~ILocalAddressProbe() = default;

  [[nodiscard]] virtual bool isLocalHost(const QString &host) const = 0;
};

} // namespace deskflow::mesh