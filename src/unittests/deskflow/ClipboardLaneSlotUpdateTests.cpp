/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/Clipboard.h"
#include "deskflow/clipboard/ClipboardLaneSlotUpdate.h"

#include <QtTest>

class ClipboardLaneSlotUpdateTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void fileSeqIncrementsIndependently()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    QCOMPARE(deskflow::clipboard::bumpFileClipboardSeq(entity), 1u);
    QCOMPARE(deskflow::clipboard::bumpFileClipboardSeq(entity), 2u);
    QCOMPARE(entity.m_fileSeqNum, 2u);
  }

  void eagerLanesBumpSeqOnlyWhenPayloadChanges()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    Clipboard source;
    QVERIFY(source.open(1));
    source.add(IClipboard::Format::Text, "a");
    source.close();

    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_textSeqNum, 1u);
    QCOMPARE(entity.m_imageSeqNum, 0u);

    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_textSeqNum, 1u);

    QVERIFY(source.open(2));
    source.add(IClipboard::Format::Text, "b");
    source.close();
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_textSeqNum, 2u);
  }

  void laneClearsWhenFormatDisappears()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    Clipboard textOnly;
    QVERIFY(textOnly.open(1));
    textOnly.add(IClipboard::Format::Text, "x");
    textOnly.close();
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, textOnly);
    QCOMPARE(entity.m_textSeqNum, 1u);

    Clipboard empty;
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, empty);
    QCOMPARE(entity.m_textSeqNum, 0u);
    QVERIFY(entity.m_textClipboardData.empty());
  }
};

QTEST_MAIN(ClipboardLaneSlotUpdateTests)
#include "ClipboardLaneSlotUpdateTests.moc"