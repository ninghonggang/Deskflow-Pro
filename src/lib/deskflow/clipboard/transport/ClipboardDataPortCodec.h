/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow {
class IStream;
}

namespace deskflow::clipboard::transport {

void writeServerDataPort(deskflow::IStream *stream, int port);

} // namespace deskflow::clipboard::transport