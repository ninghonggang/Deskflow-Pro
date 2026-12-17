/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <memory>

namespace deskflow::mesh {
class IScreenIdentity;
}

/** Platform adapter factory for W-01 (static link, no dlopen). */
std::unique_ptr<deskflow::mesh::IScreenIdentity> createScreenIdentity();