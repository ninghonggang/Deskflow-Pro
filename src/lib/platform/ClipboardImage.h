/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/IClipboard.h"

#include <QByteArray>
#include <QImage>

class QIODevice;

namespace deskflow {

class ClipboardImage
{
public:
  static QByteArray dibToImage(const QByteArray &dib, const char *format);
  //! DIB to PNG for mesh/peer sync; drops trailing all-black rows (Snipaste virtual canvas).
  static QByteArray dibToPngForSync(const QByteArray &dib);
  //! Re-encode PNG for mesh/peer sync (same crop as dibToPngForSync).
  static QByteArray pngForSync(const QByteArray &png);
  static bool writeDibAsImage(const QByteArray &dib, const char *format, QIODevice *device);
  static QByteArray imageToDib(const QByteArray &encoded, const char *format);
  static QByteArray toPng(const QByteArray &encoded, const char *format);
  static bool writeAsPng(const QByteArray &encoded, const char *format, QIODevice *device);
  static const char *qtFormat(IClipboard::Format format);
  /// Trims CF_DIB payloads that are larger than the header-described image (GlobalSize padding).
  static QByteArray clipDibPayload(const QByteArray &dib);
  static QByteArray dibToBmp(const QByteArray &dib);

private:
  static QImage decode(const QByteArray &encoded, const char *format);
  static bool write(const QImage &image, const char *format, QIODevice *device);
  static QByteArray bmpToDib(const QByteArray &bmp);

  static constexpr int kBmpSignatureSize = 2;
  static constexpr quint32 kBmpFileHeaderSize = 14;
  static constexpr quint32 kMinDibHeaderSize = 12;

  // zlib level 1: much faster than qt's default for large images, at a similar size
  static constexpr int kPngCompression = 20;

  // qt refuses to decode over 256 mb by default, which is only a 67 megapixel photo
  static constexpr int kMaxDecodeMegabytes = 1024;
};

} // namespace deskflow
