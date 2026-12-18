/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/FileDrag.h"

#include <string>
#include <vector>

namespace deskflow::clipboard {

bool clipboardMarshalledWithoutFiles(const std::string &data);

std::vector<std::string> topLevelItemNames(const deskflow::filedrag::Manifest &manifest);

} // namespace deskflow::clipboard