/*
 * Deskflow-Pro — optional mesh wire hooks (avoids client → platform link)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

namespace deskflow {
class IStream;
}

namespace deskflow::mesh::wire {

using SendScreenCatalogFn = void (*)(deskflow::IStream *stream);

using SendInputSwitchHintFn = void (*)(deskflow::IStream *stream, const QString &targetScreenName);

void setSendScreenCatalog(SendScreenCatalogFn handler);
void sendScreenCatalogIfConfigured(deskflow::IStream *stream);

void setSendInputSwitchHint(SendInputSwitchHintFn handler);
void sendInputSwitchHintIfConfigured(deskflow::IStream *stream, const QString &targetScreenName);

} // namespace deskflow::mesh::wire