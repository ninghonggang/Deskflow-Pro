/*
 * Deskflow-Pro — peer host from accepted client stream (ROAM inbound path)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <string>

namespace deskflow {
class IStream;
}

std::string peerIpv4FromClientStream(const deskflow::IStream *stream);