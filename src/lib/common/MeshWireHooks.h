/*
 * Deskflow-Pro — optional mesh wire hooks (avoids client → platform link)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow {
class IStream;
}

namespace deskflow::mesh::wire {

using SendScreenCatalogFn = void (*)(deskflow::IStream *stream);

void setSendScreenCatalog(SendScreenCatalogFn handler);
void sendScreenCatalogIfConfigured(deskflow::IStream *stream);

} // namespace deskflow::mesh::wire