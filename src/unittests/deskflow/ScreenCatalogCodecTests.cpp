/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"
#include "deskflow/mesh/ScreenCatalogCodec.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

#include <QTest>
#include <cstring>
#include <deque>

namespace {

class MemoryStream : public deskflow::IStream
{
public:
  void push(const std::string &bytes)
  {
    m_queue.push_back(bytes);
  }

  void close() override
  {
    m_queue.clear();
    m_inputShutdown = true;
  }

  uint32_t read(void *buffer, uint32_t n) override
  {
    if (m_inputShutdown || m_queue.empty() || n == 0) {
      return 0;
    }
    auto &front = m_queue.front();
    const size_t take = std::min(static_cast<size_t>(n), front.size());
    if (buffer != nullptr) {
      std::memcpy(buffer, front.data(), take);
    }
    front.erase(0, take);
    if (front.empty()) {
      m_queue.pop_front();
    }
    return static_cast<uint32_t>(take);
  }

  void write(const void *buffer, uint32_t n) override
  {
    m_written.append(static_cast<const char *>(buffer), n);
  }

  void flush() override
  {
  }

  void shutdownInput() override
  {
    close();
  }

  void shutdownOutput() override
  {
  }

  void *getEventTarget() const override
  {
    return const_cast<MemoryStream *>(this);
  }

  bool isReady() const override
  {
    return !m_inputShutdown && !m_queue.empty();
  }

  uint32_t getSize() const override
  {
    size_t total = 0;
    for (const auto &chunk : m_queue) {
      total += chunk.size();
    }
    return static_cast<uint32_t>(total);
  }

  std::string written() const
  {
    return m_written;
  }

private:
  std::deque<std::string> m_queue;
  bool m_inputShutdown = false;
  std::string m_written;
};

} // namespace

class ScreenCatalogCodecTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void roundTripCatalogAndAck();

private:
  Log m_log;
};

void ScreenCatalogCodecTests::initTestCase()
{
  m_log.setFilter(LogLevel::Level::Debug);
}

void ScreenCatalogCodecTests::roundTripCatalogAndAck()
{
  QVector<deskflow::mesh::ScreenCatalogEntry> original;
  deskflow::mesh::ScreenCatalogEntry a;
  a.stableId = QStringLiteral("uuid-a");
  a.x = 10;
  a.y = 20;
  a.w = 1920;
  a.h = 1080;
  a.flags = deskflow::mesh::ScreenCatalogPrimary;
  original.append(a);

  MemoryStream stream;
  deskflow::mesh::ScreenCatalogCodec::writeCatalog(&stream, original);
  const std::string payload = stream.written();
  QVERIFY(payload.size() >= 4);
  QCOMPARE(memcmp(payload.data(), kMsgDScreenCatalog, 4), 0);

  MemoryStream readStream;
  readStream.push(payload);
  QVector<deskflow::mesh::ScreenCatalogEntry> decoded;
  QVERIFY(deskflow::mesh::ScreenCatalogCodec::readCatalog(&readStream, decoded));
  QCOMPARE(decoded.size(), 1);
  QCOMPARE(decoded.first().stableId, a.stableId);
  QCOMPARE(decoded.first().w, a.w);
  QCOMPARE(decoded.first().flags, a.flags);

  MemoryStream ackWrite;
  deskflow::mesh::ScreenCatalogCodec::writeAck(&ackWrite, 1);
  MemoryStream ackRead;
  ackRead.push(ackWrite.written());
  quint8 accepted = 0;
  QVERIFY(deskflow::mesh::ScreenCatalogCodec::readAck(&ackRead, accepted));
  QCOMPARE(accepted, quint8(1));
}

QTEST_MAIN(ScreenCatalogCodecTests)
#include "ScreenCatalogCodecTests.moc"