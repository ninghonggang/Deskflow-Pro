/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/MeshLayoutWireHooks.h"

namespace deskflow {
class IStream;
}

namespace deskflow::mesh::wire {

namespace {
ApplyLayoutJsonFn g_applyLayoutJson = nullptr;
RequestLayoutPullFn g_requestLayoutPull = nullptr;
}

void setApplyLayoutJson(ApplyLayoutJsonFn handler)
{
  g_applyLayoutJson = handler;
}

void setRequestLayoutPull(RequestLayoutPullFn handler)
{
  g_requestLayoutPull = handler;
}

void applyLayoutJsonIfConfigured(const QString &json, deskflow::IStream *replyStream)
{
  if (g_applyLayoutJson) {
    g_applyLayoutJson(json, replyStream);
  }
}

void requestLayoutPullIfConfigured(deskflow::IStream *stream)
{
  if (g_requestLayoutPull && stream) {
    g_requestLayoutPull(stream);
  }
}

} // namespace deskflow::mesh::wire