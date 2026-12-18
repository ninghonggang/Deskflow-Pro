/*
 * Deskflow-Pro — M3-3 INSW codec tests
 */

#include "base/Log.h"
#include "deskflow/input/InputSwitchHintCodec.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"

#include <QtTest/QtTest>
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

class InputSwitchHintCodecTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void roundTripTargetScreen();

private:
  Log m_log;
};

void InputSwitchHintCodecTests::initTestCase()
{
  m_log.setFilter(LogLevel::Level::Debug);
}

void InputSwitchHintCodecTests::roundTripTargetScreen()
{
  MemoryStream stream;
  deskflow::input::InputSwitchHintCodec::writeTargetScreen(&stream, QStringLiteral("NhgMacBook"));

  const char code[4] = {'I', 'N', 'S', 'W'};
  QVERIFY(memcmp(stream.written().data(), code, 4) == 0);

  stream.push(stream.written());
  QString readBack;
  QVERIFY(deskflow::input::InputSwitchHintCodec::readTargetScreen(&stream, readBack));
  QCOMPARE(readBack, QStringLiteral("NhgMacBook"));
}

QTEST_MAIN(InputSwitchHintCodecTests)
#include "InputSwitchHintCodecTests.moc"