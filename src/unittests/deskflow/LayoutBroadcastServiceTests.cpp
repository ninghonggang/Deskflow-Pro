/*
 * Deskflow-Pro
 */

#include "deskflow/mesh/LayoutBroadcastService.h"

#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"
#include "base/Log.h"

#include <QtTest/QtTest>

#include <cstring>
#include <string>

namespace {

class BufferStream : public deskflow::IStream
{
public:
  uint32_t read(void *buffer, uint32_t n) override
  {
    if (m_pos >= m_data.size() || n == 0) {
      return 0;
    }
    const size_t take = std::min(static_cast<size_t>(n), m_data.size() - m_pos);
    if (buffer != nullptr) {
      std::memcpy(buffer, m_data.data() + m_pos, take);
    }
    m_pos += take;
    return static_cast<uint32_t>(take);
  }

  void write(const void *buffer, uint32_t n) override
  {
    const auto *bytes = static_cast<const char *>(buffer);
    m_data.insert(m_data.end(), bytes, bytes + n);
    m_pos = m_data.size();
  }

  void flush() override
  {
  }

  void close() override
  {
    m_data.clear();
    m_pos = 0;
  }

  void shutdownInput() override
  {
  }

  void shutdownOutput() override
  {
  }

  void *getEventTarget() const override
  {
    return const_cast<BufferStream *>(this);
  }

  bool isReady() const override
  {
    return m_pos < m_data.size();
  }

  uint32_t getSize() const override
  {
    return static_cast<uint32_t>(m_data.size());
  }

  void rewind()
  {
    m_pos = 0;
  }

private:
  std::vector<char> m_data;
  size_t m_pos = 0;
};

} // namespace

class LayoutBroadcastServiceTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void readRevisionAfterCodeMatchesWrite()
  {
    BufferStream wire;
    deskflow::mesh::ScreenLayout layout;
    layout.revision = 42;
    const QString json = QStringLiteral(R"({"v":1,"screens":[]})");
    deskflow::mesh::LayoutBroadcastService::writeRevision(&wire, layout, json);

    wire.rewind();
    char code[4] = {};
    QCOMPARE(wire.read(code, 4), 4u);
    QCOMPARE(QByteArray(code, 4), QByteArray("DLRV"));

    quint64 revision = 0;
    QString readJson;
    QVERIFY(deskflow::mesh::LayoutBroadcastService::readRevision(&wire, revision, readJson));
    QCOMPARE(revision, 42u);
    QCOMPARE(readJson, json);
  }

private:
  Log m_log;
};

void LayoutBroadcastServiceTests::initTestCase()
{
  m_log.setFilter(LogLevel::Level::Debug);
}

QTEST_MAIN(LayoutBroadcastServiceTests)
#include "LayoutBroadcastServiceTests.moc"