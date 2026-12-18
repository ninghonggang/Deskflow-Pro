/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/layout/ILayoutCompiler.h"

namespace deskflow::layout {

class ServerConfigLayoutCompiler final : public ILayoutCompiler
{
public:
  [[nodiscard]] bool compile(
      const deskflow::mesh::ScreenLayout &layout, ServerConfig &config, const LayoutCompileParams &params
  ) const override;
};

[[nodiscard]] const ILayoutCompiler &defaultLayoutCompiler();

} // namespace deskflow::layout