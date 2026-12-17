/*
 * Deskflow-Pro — mesh screen catalog (W-01)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QtGlobal>

#include <QString>

namespace deskflow::mesh {

enum ScreenCatalogFlag : quint8
{
  ScreenCatalogPrimary = 0x01,
};

struct ScreenCatalogEntry
{
  QString stableId;
  qint32 x = 0;
  qint32 y = 0;
  qint32 w = 0;
  qint32 h = 0;
  quint8 flags = 0;
};

} // namespace deskflow::mesh