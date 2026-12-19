/*
 * Deskflow-Pro — public input bounded-context entry (MB-I1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/input/ForegroundWindowSwitchProbe.h"
#include "deskflow/input/InputSwitchHintCodec.h"
#include "deskflow/mesh/input/MeshInputOwnership.h"
#include "deskflow/mesh/input/SwitchCondition.h"
#include "deskflow/mesh/input/SwitchConditionRegistry.h"

namespace deskflow::input {

using MeshInputOwnership = deskflow::mesh::input::MeshInputOwnership;
using SwitchEvaluationContext = deskflow::mesh::input::SwitchEvaluationContext;
using SwitchCondition = deskflow::mesh::input::SwitchCondition;
using CornerJumpZoneCondition = deskflow::mesh::input::CornerSwitchCondition;
using LockToComputerSwitchCondition = deskflow::mesh::input::LockToComputerSwitchCondition;
using SwitchConditionRegistry = deskflow::mesh::input::SwitchConditionRegistry;

} // namespace deskflow::input