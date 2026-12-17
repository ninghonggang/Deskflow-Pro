/*
 * Deskflow-Pro — mesh display layout (W-02)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QRect>
#include <QString>
#include <QVector>

namespace deskflow::mesh {

enum class ScreenPrimaryAxis : quint8
{
  Horizontal = 0,
  Vertical = 1,
};

struct ScreenPlacement
{
  QString stableId;
  QString screenName;
  QRect virtualRect;
  ScreenPrimaryAxis primaryAxis = ScreenPrimaryAxis::Horizontal;
  bool isLocal = false;
};

struct ScreenLayout
{
  QString layoutId;
  QString displayName;
  QVector<ScreenPlacement> placements;
  QString authorityStableId;
  quint64 revision = 0;
};

} // namespace deskflow::mesh