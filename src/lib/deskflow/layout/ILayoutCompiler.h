/*
 * Deskflow-Pro — layout compiler port (MB-L1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QStringList>

class ServerConfig;

namespace deskflow::mesh {
struct ScreenLayout;
}

namespace deskflow::layout {

struct LayoutCompileParams
{
  QString localComputerName;
  QStringList localExtendedDisplays;
  int gridHeight = 0;
};

class ILayoutCompiler
{
public:
  virtual ~ILayoutCompiler() = default;
  [[nodiscard]] virtual bool compile(
      const deskflow::mesh::ScreenLayout &layout, ServerConfig &config, const LayoutCompileParams &params
  ) const = 0;
};

} // namespace deskflow::layout