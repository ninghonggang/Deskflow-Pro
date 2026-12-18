/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/QtPlatformEventPump.h"

#if defined(__APPLE__)

#include <QEventLoop>

namespace deskflow::platform {

void QtPlatformEventPump::pumpOnce(int milliseconds)
{
  QEventLoop loop;
  loop.processEvents(QEventLoop::AllEvents, milliseconds);
}

} // namespace deskflow::platform

#endif