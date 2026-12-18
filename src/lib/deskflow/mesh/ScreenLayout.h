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

enum class LayoutEditSource : quint8
{
  /** Generated from monitors / bootstrap / auto-heal. */
  Default = 0,
  /** User changed screen layout grid and applied. */
  Manual = 1,
};

enum class ScreenPlacementKind : quint8
{
  /** Barrier client (one per Deskflow-installed computer in the group). */
  MeshComputer = 0,
  /**
   * Physical monitor on a host; layout/preview only — no mesh listen/dial or barrier grid cell.
   * hostComputerName = owning MeshComputer screen name.
   */
  DisplayTile = 1,
};

struct ScreenPlacement
{
  QString stableId;
  QString screenName;
  QRect virtualRect;
  ScreenPrimaryAxis primaryAxis = ScreenPrimaryAxis::Horizontal;
  bool isLocal = false;
  ScreenPlacementKind kind = ScreenPlacementKind::MeshComputer;
  /** Client screen name for DisplayTile; empty means same as screenName. */
  QString hostComputerName;
};

struct ScreenLayout
{
  QString layoutId;
  QString displayName;
  QVector<ScreenPlacement> placements;
  QString authorityStableId;
  quint64 revision = 0;
  /** UTC epoch ms; used with editSource for pairwise conflict resolution. */
  quint64 modifiedAtUtcMs = 0;
  LayoutEditSource editSource = LayoutEditSource::Default;
};

} // namespace deskflow::mesh