/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/ScreenLayout.h"

#include <QString>
#include <optional>

namespace deskflow::mesh {

class LayoutJsonCodec
{
public:
  [[nodiscard]] static QString serialize(const ScreenLayout &layout);
  [[nodiscard]] static std::optional<ScreenLayout> parse(const QString &json);
};

} // namespace deskflow::mesh