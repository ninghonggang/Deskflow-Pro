/*
 * Deskflow-Pro — apply peer/local clipboard updates per eager lane (Phase 1 P0)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/clipboard/ServerClipboardSlotStore.h"

class Clipboard;

namespace deskflow::clipboard {

//! Updates text/image lane caches and seq counters from a full clipboard snapshot.
void applyEagerLanesFromClipboard(ServerClipboardSlotEntity &entity, const Clipboard &source);

//! Allocates the next server-side file-lane sequence (independent of platform grab seq).
uint32_t bumpFileClipboardSeq(ServerClipboardSlotEntity &entity);

void clearTextLane(ServerClipboardSlotEntity &entity);
void clearImageLane(ServerClipboardSlotEntity &entity);
void clearEagerLanes(ServerClipboardSlotEntity &entity);

} // namespace deskflow::clipboard