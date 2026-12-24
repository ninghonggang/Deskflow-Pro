/*
 * Deskflow-Pro — Phase 1 three-way clipboard lane isolation
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardEagerLanes.h"

#include <QtTest>

class ClipboardThreeWayIsolationTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void textLaneExcludesBitmap()
  {
    Clipboard full;
    QVERIFY(full.open(1));
    full.add(IClipboard::Format::Text, "hello");
    full.add(IClipboard::Format::PNG, "fake-png-bytes");
    full.close();

    Clipboard textLane;
    QVERIFY(deskflow::clipboard::fillTextLaneView(full, textLane));
    QVERIFY(textLane.open(0));
    QVERIFY(textLane.has(IClipboard::Format::Text));
    QVERIFY(!textLane.has(IClipboard::Format::PNG));
    textLane.close();
  }

  void imageLaneExcludesText()
  {
    Clipboard full;
    QVERIFY(full.open(2));
    full.add(IClipboard::Format::Text, "ignored");
    full.add(IClipboard::Format::Bitmap, "bmp");
    full.close();

    Clipboard imageLane;
    QVERIFY(deskflow::clipboard::fillImageLaneView(full, imageLane));
    QVERIFY(imageLane.open(0));
    QVERIFY(imageLane.has(IClipboard::Format::Bitmap));
    QVERIFY(!imageLane.has(IClipboard::Format::Text));
    imageLane.close();
  }

  void marshalledLaneDetection()
  {
    Clipboard full;
    QVERIFY(full.open(3));
    full.add(IClipboard::Format::HTML, "<p>x</p>");
    full.close();
    const std::string marshalled = full.marshall();
    QVERIFY(deskflow::clipboard::marshalledPayloadHasTextLane(marshalled));
    QVERIFY(!deskflow::clipboard::marshalledPayloadHasImageLane(marshalled));
  }
};

QTEST_MAIN(ClipboardThreeWayIsolationTests)
#include "ClipboardThreeWayIsolationTests.moc"