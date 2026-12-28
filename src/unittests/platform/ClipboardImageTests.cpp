/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ClipboardImageTests.h"

#include "platform/ClipboardImage.h"

#include <QBuffer>
#include <QImage>
#include <QImageWriter>
#include <QtEndian>

using deskflow::ClipboardImage;

namespace {

QByteArray imageToPngBytes(const QImage &image)
{
  QByteArray png;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  if (!image.save(&buffer, "PNG"))
    return {};
  return png;
}

} // namespace

void ClipboardImageTests::initTestCase()
{
  m_arch.init();
  m_log.setFilter(LogLevel::Level::Debug);
}

void ClipboardImageTests::imageToDib_png_returnsDibWithImageSize()
{
  QImage image(2, 3, QImage::Format_RGB32);
  image.fill(Qt::red);
  QByteArray png;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(image.save(&buffer, "PNG"));

  const auto dib = ClipboardImage::imageToDib(png, "PNG");

  QVERIFY(dib.size() > 40);
  QCOMPARE(qFromLittleEndian<quint32>(dib.constData()), quint32(40));
  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 4), 2);
  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 8), 3);
}

void ClipboardImageTests::imageToDib_bmp_returnsDibWithImageSize()
{
  QImage image(4, 5, QImage::Format_RGB32);
  image.fill(Qt::blue);
  QByteArray bmp;
  QBuffer buffer(&bmp);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(image.save(&buffer, "BMP"));

  const auto dib = ClipboardImage::imageToDib(bmp, "BMP");

  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 4), 4);
  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 8), 5);
}

void ClipboardImageTests::imageToDib_jpeg_returnsDibWithImageSize()
{
  if (!QImageWriter::supportedImageFormats().contains("jpeg"))
    QSKIP("qt jpeg plugin not installed");

  QImage image(6, 7, QImage::Format_RGB32);
  image.fill(Qt::green);
  QByteArray jpeg;
  QBuffer buffer(&jpeg);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(image.save(&buffer, "JPEG"));

  const auto dib = ClipboardImage::imageToDib(jpeg, "JPEG");

  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 4), 6);
  QCOMPARE(qFromLittleEndian<qint32>(dib.constData() + 8), 7);
}

void ClipboardImageTests::toPng_jpeg_returnsPngWithImageSize()
{
  if (!QImageWriter::supportedImageFormats().contains("jpeg"))
    QSKIP("qt jpeg plugin not installed");

  QImage image(6, 7, QImage::Format_RGB32);
  image.fill(Qt::green);
  QByteArray jpeg;
  QBuffer buffer(&jpeg);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(image.save(&buffer, "JPEG"));

  const auto png = QImage::fromData(ClipboardImage::toPng(jpeg, "JPEG"), "PNG");

  QCOMPARE(png.size(), QSize(6, 7));
}

void ClipboardImageTests::dibToImage_dibFromPng_keepsPixels()
{
  QImage image(2, 2, QImage::Format_RGB32);
  image.setPixel(0, 0, qRgb(255, 0, 0));
  image.setPixel(1, 0, qRgb(0, 255, 0));
  image.setPixel(0, 1, qRgb(0, 0, 255));
  image.setPixel(1, 1, qRgb(255, 255, 255));
  QByteArray png;
  QBuffer buffer(&png);
  buffer.open(QIODevice::WriteOnly);
  QVERIFY(image.save(&buffer, "PNG"));

  const auto dib = ClipboardImage::imageToDib(png, "PNG");
  const auto roundTrip = QImage::fromData(ClipboardImage::dibToImage(dib, "PNG"), "PNG");

  QCOMPARE(roundTrip.convertToFormat(QImage::Format_RGB32), image);
}

void ClipboardImageTests::imageToDib_notAnImage_returnsEmpty()
{
  QVERIFY(ClipboardImage::imageToDib("not an image", "PNG").isEmpty());
}

void ClipboardImageTests::clipDibPayload_trimsTrailingPadding()
{
  QImage image(3, 2, QImage::Format_RGB32);
  image.fill(Qt::magenta);
  const QByteArray png = imageToPngBytes(image);
  QVERIFY(!png.isEmpty());
  const auto dib = ClipboardImage::imageToDib(png, "PNG");
  QVERIFY(!dib.isEmpty());

  QByteArray padded = dib;
  padded.append(QByteArray(4096, '\xcd'));
  const auto clipped = ClipboardImage::clipDibPayload(padded);

  QCOMPARE(clipped.size(), dib.size());
  QCOMPARE(ClipboardImage::clipDibPayload(dib), dib);
}

void ClipboardImageTests::dibToImage_topDownNegativeHeight()
{
  QImage image(2, 2, QImage::Format_RGB32);
  image.setPixel(0, 0, qRgb(10, 20, 30));
  image.setPixel(1, 1, qRgb(40, 50, 60));
  const QByteArray png = imageToPngBytes(image);
  QVERIFY(!png.isEmpty());
  auto dib = ClipboardImage::imageToDib(png, "PNG");
  QVERIFY(dib.size() >= 40);
  const qint32 height = qFromLittleEndian<qint32>(dib.constData() + 8);
  qToLittleEndian<qint32>(-height, reinterpret_cast<uchar *>(dib.data()) + 8);

  const auto encoded = ClipboardImage::dibToImage(dib, "PNG");
  QVERIFY(!encoded.isEmpty());
  const QImage roundTrip = QImage::fromData(encoded, "PNG");
  QCOMPARE(roundTrip.size(), image.size());
}

void ClipboardImageTests::dibToBmp_emptyOrTruncatedHeader_returnsEmpty()
{
  QVERIFY(ClipboardImage::dibToBmp({}).isEmpty());
  QVERIFY(ClipboardImage::dibToBmp(QByteArray(8, 0)).isEmpty());
}

void ClipboardImageTests::pngForSync_cropsTrailingBlackRows()
{
  QImage image(40, 60, QImage::Format_RGB32);
  image.fill(Qt::black);
  for (int y = 0; y < 12; ++y) {
    for (int x = 0; x < image.width(); ++x) {
      image.setPixel(x, y, qRgb(40, 41, 42));
    }
  }
  const QByteArray png = imageToPngBytes(image);
  const QByteArray synced = ClipboardImage::pngForSync(png);
  QVERIFY(!synced.isEmpty());
  const int outHeight = QImage::fromData(synced, "PNG").height();
  QVERIFY(outHeight < image.height());
  QVERIFY(outHeight >= 10);
}

void ClipboardImageTests::dibToPngForSync_cropsTrailingBlackRows()
{
  QImage image(32, 48, QImage::Format_RGB32);
  image.fill(Qt::black);
  for (int y = 0; y < 10; ++y) {
    for (int x = 0; x < image.width(); ++x) {
      image.setPixel(x, y, qRgb(1, 2, 3));
    }
  }
  const QByteArray dib = ClipboardImage::imageToDib(imageToPngBytes(image), "PNG");
  QVERIFY(!dib.isEmpty());
  const QByteArray png = ClipboardImage::dibToPngForSync(dib);
  QVERIFY(!png.isEmpty());
  const QImage out = QImage::fromData(png, "PNG");
  QVERIFY(out.height() < image.height());
  QVERIFY(out.height() >= 1);
  QCOMPARE(out.pixel(0, 0), qRgb(1, 2, 3));
}

void ClipboardImageTests::clipDibPayload_doesNotExpandHeightFromPadding()
{
  QImage image(8, 3, QImage::Format_RGB32);
  image.fill(Qt::green);
  const QByteArray png = imageToPngBytes(image);
  QVERIFY(!png.isEmpty());
  const auto dib = ClipboardImage::imageToDib(png, "PNG");
  QVERIFY(!dib.isEmpty());

  const qint32 declaredHeight = qFromLittleEndian<qint32>(dib.constData() + 8);
  const quint32 absDeclared = static_cast<quint32>(std::abs(static_cast<qint64>(declaredHeight)));

  QByteArray padded = dib;
  const quint32 rowBytes = ((8u * 32u + 31u) / 32u) * 4u;
  padded.append(QByteArray(static_cast<int>(rowBytes * 20), '\x00'));

  const auto clipped = ClipboardImage::clipDibPayload(padded);
  const qint32 clippedHeight = qFromLittleEndian<qint32>(clipped.constData() + 8);
  QCOMPARE(std::abs(clippedHeight), static_cast<int>(absDeclared));
  QVERIFY(!ClipboardImage::dibToImage(clipped, "PNG").isEmpty());
}

void ClipboardImageTests::dibToImage_oversizedGlobalBuffer_stillDecodes()
{
  QImage image(4, 4, QImage::Format_RGB32);
  image.fill(Qt::cyan);
  const QByteArray png = imageToPngBytes(image);
  QVERIFY(!png.isEmpty());
  QByteArray dib = ClipboardImage::imageToDib(png, "PNG");
  dib.append(QByteArray(8192, '\x00'));

  const auto encoded = ClipboardImage::dibToImage(dib, "PNG");
  QVERIFY(!encoded.isEmpty());
  QCOMPARE(QImage::fromData(encoded, "PNG").size(), image.size());
}

QTEST_MAIN(ClipboardImageTests)
