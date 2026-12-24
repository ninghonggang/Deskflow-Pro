/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClipboard.h"

class Clipboard;

namespace deskflow::clipboard {

//! Fill \p lane with Text/HTML/RTF only (clears other formats). Returns false if source cannot be read.
bool fillTextLaneView(const IClipboard &source, Clipboard &lane);

//! Fill \p lane with image formats only. Returns false if source cannot be read.
bool fillImageLaneView(const IClipboard &source, Clipboard &lane);

bool marshalledPayloadHasTextLane(const std::string &marshalled);
bool marshalledPayloadHasImageLane(const std::string &marshalled);

} // namespace deskflow::clipboard