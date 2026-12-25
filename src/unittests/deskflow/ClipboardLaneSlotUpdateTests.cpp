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
    QCOMPARE(entity.m_file.m_seqNum, 2u);
  }

  void eagerLanesBumpSeqOnlyWhenPayloadChanges()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    Clipboard source;
    QVERIFY(source.open(1));
    source.add(IClipboard::Format::Text, "a");
    source.close();

    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_text.m_seqNum, 1u);
    QCOMPARE(entity.m_image.m_seqNum, 0u);

    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_text.m_seqNum, 1u);

    QVERIFY(source.open(2));
    source.add(IClipboard::Format::Text, "b");
    source.close();
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, source);
    QCOMPARE(entity.m_text.m_seqNum, 2u);
  }

  void slotEntityHasPhysicalLaneMembers()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    entity.m_text.m_seqNum = 1;
    entity.m_image.m_seqNum = 2;
    entity.m_file.m_seqNum = 3;
    QVERIFY(entity.m_barrier.m_seqNum != entity.m_text.m_seqNum);
    QCOMPARE(entity.m_file.m_seqNum, 3u);
  }

  void laneClearsWhenFormatDisappears()
  {
    deskflow::clipboard::ServerClipboardSlotEntity entity;
    Clipboard textOnly;
    QVERIFY(textOnly.open(1));
    textOnly.add(IClipboard::Format::Text, "x");
    textOnly.close();
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, textOnly);
    QCOMPARE(entity.m_text.m_seqNum, 1u);

    Clipboard empty;
    deskflow::clipboard::applyEagerLanesFromClipboard(entity, empty);
    QCOMPARE(entity.m_text.m_seqNum, 0u);
    QVERIFY(entity.m_text.m_marshalledData.empty());
  }
};

QTEST_MAIN(ClipboardLaneSlotUpdateTests)
#include "ClipboardLaneSlotUpdateTests.moc"