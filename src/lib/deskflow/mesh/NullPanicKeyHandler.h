/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/mesh/IPanicKeyHandler.h"

namespace deskflow::mesh {

class NullPanicKeyHandler final : public IPanicKeyHandler
{
public:
  bool onPanicKeyPressed() override;
};

IPanicKeyHandler &defaultPanicKeyHandler();

} // namespace deskflow::mesh