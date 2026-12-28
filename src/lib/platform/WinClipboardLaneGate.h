/*
 * Deskflow-Pro — text/image vs file clipboard lane gates (Windows).
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace deskflow::platform::win {

//! Marshalled eager payload with only the header and no formats.
inline bool clipboardSnapshotIsEmptyEager(size_t marshalledBytes, bool hasAuxiliaryFilePaths)
{
  return marshalledBytes <= 4 && !hasAuxiliaryFilePaths;
}

//! True when the OS clipboard still shows only our delayed CF_HDROP placeholder (same seq as offer install).
inline bool shouldIgnoreEmptySnapshotForFileOffer(
    bool filePromiseActive,
    uint32_t promiseInstallSeq,
    uint32_t currentClipboardSeq,
    size_t marshalledBytes,
    bool hasAuxiliaryFilePaths
)
{
  if (!filePromiseActive || promiseInstallSeq == 0) {
    return false;
  }
  if (currentClipboardSeq != promiseInstallSeq) {
  // User replaced the clipboard (e.g. screenshot); non-file lanes may read.
    return false;
  }
  return clipboardSnapshotIsEmptyEager(marshalledBytes, hasAuxiliaryFilePaths);
}

//! Background read results must not be dropped for an eager text/image copy while a file offer is active.
inline bool shouldDiscardBackgroundReadForFilePromise(
    bool filePromiseActive,
    uint32_t promiseInstallSeq,
    uint32_t readingSeq,
    size_t marshalledBytes,
    bool hasReadingFilePaths
)
{
  if (!filePromiseActive || promiseInstallSeq == 0) {
    return false;
  }
  if (readingSeq != promiseInstallSeq) {
    return false;
  }
  return clipboardSnapshotIsEmptyEager(marshalledBytes, hasReadingFilePaths);
}

} // namespace deskflow::platform::win