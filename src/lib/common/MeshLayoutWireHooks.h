/*
 * Deskflow-Pro — mesh layout wire hooks (client core ↔ app)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QString;

namespace deskflow {
class IStream;
}

namespace deskflow::mesh::wire {

using ApplyLayoutJsonFn = void (*)(const QString &json, deskflow::IStream *replyStream);
using RequestLayoutPullFn = void (*)(deskflow::IStream *stream);

void setApplyLayoutJson(ApplyLayoutJsonFn handler);
void setRequestLayoutPull(RequestLayoutPullFn handler);

void applyLayoutJsonIfConfigured(const QString &json, deskflow::IStream *replyStream = nullptr);
void requestLayoutPullIfConfigured(deskflow::IStream *stream);

} // namespace deskflow::mesh::wire