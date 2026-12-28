/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/ClipboardImage.h"

#include "base/Log.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>

#include <QBuffer>
#include <QDataStream>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QtEndian>

namespace {

constexpr quint32 kBiRgb = 0;
constexpr quint32 kBiBitfields = 3;
constexpr quint32 kBitmapCoreHeaderSize = 12;
constexpr quint32 kBitmapInfoHeaderSize = 40;

struct DibLayout
{
  bool ok = false;
  qint32 width = 0;
  qint32 height = 0;
  quint16 bitCount = 0;
  quint32 pixelOffset = 0;
  quint32 payloadSize = 0;
};

bool readU16(const QByteArray &dib, qsizetype offset, quint16 &value)
{
  if (offset + 2 > dib.size())
    return false;
  value = qFromLittleEndian<quint16>(dib.constData() + offset);
  return true;
}

bool readU32(const QByteArray &dib, qsizetype offset, quint32 &value)
{
  if (offset + 4 > dib.size())
    return false;
  value = qFromLittleEndian<quint32>(dib.constData() + offset);
  return true;
}

bool readI32(const QByteArray &dib, qsizetype offset, qint32 &value)
{
  if (offset + 4 > dib.size())
    return false;
  value = qFromLittleEndian<qint32>(dib.constData() + offset);
  return true;
}

DibLayout analyseDib(const QByteArray &dib)
{
  DibLayout layout;
  if (dib.size() < static_cast<qint64>(sizeof(quint32)))
    return layout;

  quint32 headerSize;
  if (!readU32(dib, 0, headerSize))
    return layout;
  if (headerSize < kBitmapCoreHeaderSize || headerSize > static_cast<quint32>(dib.size()))
    return layout;

  quint32 pixelOffset = headerSize;
  quint16 planes = 0;
  quint32 compression = kBiRgb;
  quint32 sizeImage = 0;
  quint32 colorUsed = 0;

  if (headerSize == kBitmapCoreHeaderSize) {
    quint16 width16;
    quint16 height16;
    if (!readU16(dib, 4, width16) || !readU16(dib, 6, height16) || !readU16(dib, 8, planes) ||
        !readU16(dib, 10, layout.bitCount))
      return layout;
    layout.width = width16;
    layout.height = static_cast<qint32>(height16);
    if (layout.bitCount <= 8)
      pixelOffset += (1u << layout.bitCount) * 3u;
  } else if (headerSize >= kBitmapInfoHeaderSize) {
    if (!readI32(dib, 4, layout.width) || !readI32(dib, 8, layout.height) || !readU16(dib, 12, planes) ||
        !readU16(dib, 14, layout.bitCount) || !readU32(dib, 16, compression) || !readU32(dib, 20, sizeImage))
      return layout;
    readU32(dib, 32, colorUsed);
    if (layout.bitCount <= 8) {
      const quint32 colors = colorUsed != 0 ? colorUsed : (1u << layout.bitCount);
      pixelOffset += colors * 4u;
    } else if (compression == kBiBitfields && layout.bitCount >= 16 && headerSize == kBitmapInfoHeaderSize)
      pixelOffset += 12u;
  } else {
    return layout;
  }

  if (planes != 1 || layout.width <= 0)
    return layout;

  const quint32 absHeight = static_cast<quint32>(std::abs(static_cast<qint64>(layout.height)));
  if (absHeight == 0 || layout.bitCount == 0)
    return layout;

  const quint32 rowBytes = ((static_cast<quint32>(layout.width) * layout.bitCount + 31u) / 32u) * 4u;
  quint32 imageBytes = sizeImage;
  if (imageBytes == 0) {
    if (rowBytes > std::numeric_limits<quint32>::max() / absHeight)
      return layout;
    imageBytes = rowBytes * absHeight;
  }

  if (pixelOffset > static_cast<quint32>(dib.size()))
    return layout;

  const quint32 computedEnd = pixelOffset + imageBytes;
  const quint32 payloadSize = std::min(computedEnd, static_cast<quint32>(dib.size()));
  if (payloadSize <= pixelOffset && imageBytes > 0)
    return layout;

  layout.pixelOffset = pixelOffset;
  layout.payloadSize = payloadSize;
  layout.ok = true;
  return layout;
}

} // namespace

namespace deskflow {

QByteArray ClipboardImage::dibToImage(const QByteArray &dib, const char *format)
{
  QByteArray encoded;
  QBuffer buf(&encoded);
  buf.open(QIODevice::WriteOnly);
  return writeDibAsImage(dib, format, &buf) ? encoded : QByteArray{};
}

namespace {
// Snipaste virtual canvases keep padding rows that are mostly black but not pixel-perfect zero.
constexpr int kEmptyRowAvgChannelSum = 8;

QImage asRgb32(const QImage &image)
{
  if (image.format() == QImage::Format_RGB32 || image.format() == QImage::Format_ARGB32) {
    return image;
  }
  return image.convertToFormat(QImage::Format_RGB32);
}

qint64 rowBgrSum(const QImage &rgb, int y)
{
  qint64 sum = 0;
  const int width = rgb.width();
  const auto *line = rgb.constScanLine(y);
  for (int x = 0; x < width; ++x) {
    const auto *pixel = line + x * 4;
    sum += pixel[0] + pixel[1] + pixel[2];
  }
  return sum;
}

bool rowLooksLikeEmptyPadding(const QImage &rgb, int y)
{
  const qint64 threshold = static_cast<qint64>(rgb.width()) * 3 * kEmptyRowAvgChannelSum;
  return rowBgrSum(rgb, y) < threshold;
}

QImage cropVirtualCanvasPadding(const QImage &image)
{
  if (image.isNull() || image.height() <= 1) {
    return image;
  }
  const QImage rgb = asRgb32(image);
  const int width = rgb.width();
  const int height = rgb.height();
  int first = 0;
  int last = height - 1;
  while (first < height && rowLooksLikeEmptyPadding(rgb, first)) {
    ++first;
  }
  while (last > first && rowLooksLikeEmptyPadding(rgb, last)) {
    --last;
  }
  if (first == 0 && last == height - 1) {
    return image;
  }
  LOG_INFO("clipboard image: cropped virtual padding %dx%d -> %dx%d", width, height, width, last - first + 1);
  return rgb.copy(0, first, width, last - first + 1);
}

QImage imageFromTopDown32bppDib(const QByteArray &dib)
{
  if (dib.size() < 40) {
    return {};
  }
  const auto *raw = dib.constData();
  const quint32 headerSize = qFromLittleEndian<quint32>(raw);
  const qint32 width = qFromLittleEndian<qint32>(raw + 4);
  const qint32 height = qFromLittleEndian<qint32>(raw + 8);
  const quint16 bitCount = qFromLittleEndian<quint16>(raw + 14);
  const quint32 compression = qFromLittleEndian<quint32>(raw + 16);
  if (width <= 0 || headerSize < 40u || bitCount != 32 || compression != 0u) {
    return {};
  }
  const int absHeight = static_cast<int>(std::abs(static_cast<qint64>(height)));
  const qsizetype need =
      static_cast<qsizetype>(headerSize) + static_cast<qsizetype>(width) * absHeight * static_cast<qsizetype>(4);
  if (dib.size() < need) {
    return {};
  }
  const auto *bits = reinterpret_cast<const uchar *>(dib.constData() + headerSize);
  QImage wrapped(bits, width, absHeight, width * 4, QImage::Format_RGB32);
  if (wrapped.isNull()) {
    return {};
  }
  QImage copy = wrapped.copy();
  if (height > 0) {
    copy = copy.mirrored(false, true);
  }
  return copy;
}
} // namespace

QByteArray ClipboardImage::dibToPngForSync(const QByteArray &dib)
{
  QImage image = imageFromTopDown32bppDib(dib);
  if (image.isNull()) {
    const auto bmpFile = dibToBmp(dib);
    if (bmpFile.isEmpty()) {
      return pngForSync(dibToImage(dib, "PNG"));
    }
    image = decode(bmpFile, "BMP");
  }
  if (image.isNull()) {
    return {};
  }
  LOG_INFO("clipboard image: decoded DIB %dx%d for sync", image.width(), image.height());
  image = cropVirtualCanvasPadding(image);
  QByteArray png;
  QBuffer buf(&png);
  buf.open(QIODevice::WriteOnly);
  return write(image, "PNG", &buf) ? png : QByteArray{};
}

QByteArray ClipboardImage::pngForSync(const QByteArray &png)
{
  if (png.isEmpty()) {
    return png;
  }
  auto image = decode(png, "PNG");
  if (image.isNull()) {
    return png;
  }
  LOG_INFO("clipboard image: decoded PNG %dx%d for sync", image.width(), image.height());
  const QImage cropped = cropVirtualCanvasPadding(image);
  if (cropped.size() == image.size()) {
    return png;
  }
  QByteArray out;
  QBuffer buf(&out);
  buf.open(QIODevice::WriteOnly);
  return write(cropped, "PNG", &buf) ? out : png;
}

bool ClipboardImage::writeDibAsImage(const QByteArray &dib, const char *format, QIODevice *device)
{
  const auto bmpFile = dibToBmp(dib);
  if (bmpFile.isEmpty()) {
    const auto layout = analyseDib(dib);
    if (dib.isEmpty())
      LOG_WARN("clipboard bitmap data is empty");
    else if (!layout.ok)
      LOG_WARN("clipboard bitmap dib header is invalid (dibSize=%lld)", static_cast<long long>(dib.size()));
    else
      LOG_WARN(
          "clipboard bitmap data is malformed (%dx%d %dbpp dibSize=%lld payload=%u)", layout.width, layout.height,
          layout.bitCount, static_cast<long long>(dib.size()), layout.payloadSize
      );
    return false;
  }

  const auto image = decode(bmpFile, "BMP");
  return !image.isNull() && write(image, format, device);
}

QByteArray ClipboardImage::imageToDib(const QByteArray &encoded, const char *format)
{
  const auto image = decode(encoded, format);
  QByteArray bmp;
  QBuffer buf(&bmp);
  buf.open(QIODevice::WriteOnly);
  return !image.isNull() && write(image, "BMP", &buf) ? bmpToDib(bmp) : QByteArray{};
}

QByteArray ClipboardImage::toPng(const QByteArray &encoded, const char *format)
{
  QByteArray png;
  QBuffer buf(&png);
  buf.open(QIODevice::WriteOnly);
  return writeAsPng(encoded, format, &buf) ? png : QByteArray{};
}

bool ClipboardImage::writeAsPng(const QByteArray &encoded, const char *format, QIODevice *device)
{
  const auto image = decode(encoded, format);
  return !image.isNull() && write(image, "PNG", device);
}

const char *ClipboardImage::qtFormat(IClipboard::Format format)
{
  const char *name = nullptr;
  if (format == IClipboard::Format::PNG)
    name = "PNG";
  else if (format == IClipboard::Format::JPEG)
    name = "JPEG";
  else if (format == IClipboard::Format::WebP)
    name = "WEBP";
  else if (format == IClipboard::Format::TIFF)
    name = "TIFF";
  return name;
}

QImage ClipboardImage::decode(const QByteArray &encoded, const char *format)
{
  QImageReader::setAllocationLimit(kMaxDecodeMegabytes);
  QImage image;
  if (!image.loadFromData(encoded, format))
    LOG_WARN("failed to decode clipboard image, format: %s", format);
  return image;
}

bool ClipboardImage::write(const QImage &image, const char *format, QIODevice *device)
{
  QImageWriter writer(device, format);
  if (qstricmp(format, "PNG") == 0)
    writer.setCompression(kPngCompression);

  const bool written = writer.write(image);
  if (!written)
    LOG_WARN("failed to encode clipboard image, format: %s", format);
  return written;
}

QByteArray ClipboardImage::clipDibPayload(const QByteArray &dib)
{
  const auto layout = analyseDib(dib);
  if (!layout.ok || layout.payloadSize == 0)
    return {};

  QByteArray out = dib.left(static_cast<qsizetype>(layout.payloadSize));
  if (out.size() < static_cast<qsizetype>(kBitmapInfoHeaderSize))
    return out;

  quint32 headerSize = 0;
  readU32(out, 0, headerSize);
  if (headerSize < kBitmapInfoHeaderSize)
    return out;

  qint32 width = 0;
  qint32 height = 0;
  quint16 bitCount = 0;
  if (!readI32(out, 4, width) || !readI32(out, 8, height) || !readU16(out, 14, bitCount))
    return out;
  if (width <= 0 || bitCount == 0)
    return out;

  const quint32 absHeight = static_cast<quint32>(std::abs(static_cast<qint64>(height)));
  const quint32 rowBytes = ((static_cast<quint32>(width) * bitCount + 31u) / 32u) * 4u;
  const quint32 pixelOffset = headerSize <= static_cast<quint32>(out.size()) ? headerSize : 0;
  const quint32 available = static_cast<quint32>(out.size()) - pixelOffset;
  if (rowBytes == 0 || available < rowBytes)
    return out;

  const quint32 actualHeight = available / rowBytes;
  // Only shrink when the declared height needs more pixels than the buffer holds.
  // Do not grow height from trailing GlobalAlloc padding (Snipaste and others): that
  // pastes extra black rows on the peer.
  if (actualHeight != 0 && actualHeight < absHeight) {
    const qint32 signedHeight = height < 0 ? -static_cast<qint32>(actualHeight) : static_cast<qint32>(actualHeight);
    qToLittleEndian<qint32>(signedHeight, reinterpret_cast<quint8 *>(out.data()) + 8);
    qToLittleEndian<quint32>(actualHeight * rowBytes, reinterpret_cast<quint8 *>(out.data()) + 20);
    out.truncate(static_cast<qsizetype>(pixelOffset + actualHeight * rowBytes));
  } else if (rowBytes > 0 && absHeight > 0) {
    const quint32 expectedBytes = absHeight * rowBytes;
    if (available > expectedBytes)
      out.truncate(static_cast<qsizetype>(pixelOffset + expectedBytes));
  }
  return out;
}

QByteArray ClipboardImage::dibToBmp(const QByteArray &dib)
{
  const auto clipped = clipDibPayload(dib);
  if (clipped.isEmpty())
    return {};

  quint32 headerSize;
  std::memcpy(&headerSize, clipped.constData(), sizeof(headerSize));
  headerSize = qFromLittleEndian(headerSize);

  const auto fileSize = static_cast<quint32>(kBmpFileHeaderSize + clipped.size());
  const quint32 pixelOffset = kBmpFileHeaderSize + headerSize;

  QByteArray bmp;
  QDataStream ds(&bmp, QIODevice::WriteOnly);
  ds.setByteOrder(QDataStream::LittleEndian);
  ds.writeRawData("BM", kBmpSignatureSize);
  ds << fileSize;
  ds << quint32(0);
  ds << pixelOffset;
  ds.writeRawData(clipped.constData(), clipped.size());
  return bmp;
}

QByteArray ClipboardImage::bmpToDib(const QByteArray &bmp)
{
  if (bmp.size() < kBmpFileHeaderSize)
    return {};

  return bmp.mid(kBmpFileHeaderSize);
}

} // namespace deskflow