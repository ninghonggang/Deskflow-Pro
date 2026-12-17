/*
 * Deskflow-Pro — process-wide active screen (G1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IInputRouter.h"

#include <QString>

namespace deskflow::mesh {

IInputRouter &runtimeInputRouter();
void notifyActiveScreenFromCore(const QString &screenName);

} // namespace deskflow::mesh