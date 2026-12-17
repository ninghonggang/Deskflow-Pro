/*
 * Deskflow-Pro — kMsgDHostAppearance wire helper (M4)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QString;

namespace deskflow {
class IStream;
}

namespace deskflow::mesh {

class HostAppearanceBroadcast
{
public:
  static void writeAppearance(deskflow::IStream *stream, bool darkTheme);
  static bool readAppearance(deskflow::IStream *stream, bool &darkTheme);
};

} // namespace deskflow::mesh