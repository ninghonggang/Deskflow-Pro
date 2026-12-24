/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "base/Log.h"
#include "deskflow/clipboard/CapabilityFlags.h"
#include "deskflow/clipboard/IClipboardFilePort.h"
#include "deskflow/clipboard/IFilePromiseProvider.h"
#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"
#include "deskflow/clipboard/SafeClipboardFilePort.h"

#include <QtTest>

#include <stdexcept>

namespace deskflow::clipboard {

class ThrowingGetFilePort final : public IClipboardFilePort
{
public:
  CapabilitySet capabilities() const override
  {
    return kPlatformFileRead | kPlatformFilePromise;
  }

  bool getFilePaths(ClipboardID, std::vector<std::string> &) const override
  {
    throw std::runtime_error("boom-get");
  }

  bool setFilePromise(const std::vector<std::string> &, std::shared_ptr<IFilePromiseProvider>) override
  {
    return true;
  }

  void clearFilePromise() override
  {
  }

  bool promiseActive() const override
  {
    return false;
  }
};

class ThrowingSetFilePort final : public IClipboardFilePort
{
public:
  CapabilitySet capabilities() const override
  {
    return kPlatformFileRead | kPlatformFilePromise;
  }

  bool getFilePaths(ClipboardID, std::vector<std::string> &paths) const override
  {
    paths.clear();
    return false;
  }

  bool setFilePromise(const std::vector<std::string> &, std::shared_ptr<IFilePromiseProvider>) override
  {
    throw std::runtime_error("boom-set");
  }

  void clearFilePromise() override
  {
  }

  bool promiseActive() const override
  {
    return false;
  }
};

class ThrowingClearFilePort final : public IClipboardFilePort
{
public:
  CapabilitySet capabilities() const override
  {
    return kPlatformFileRead | kPlatformFilePromise;
  }

  bool getFilePaths(ClipboardID, std::vector<std::string> &paths) const override
  {
    paths.clear();
    return false;
  }

  bool setFilePromise(const std::vector<std::string> &, std::shared_ptr<IFilePromiseProvider>) override
  {
    return true;
  }

  void clearFilePromise() override
  {
    throw std::runtime_error("boom-clear");
  }

  bool promiseActive() const override
  {
    return false;
  }
};

} // namespace deskflow::clipboard

class ClipboardModuleRegistryTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase()
  {
    m_log.setFilter(LogLevel::Level::Error);
  }

  void hostSelectsNativeModuleNotFallback()
  {
    deskflow::clipboard::registerBuiltinClipboardModules();
    const auto &registry = deskflow::clipboard::PlatformClipboardModuleRegistry::instance();
    const auto *module = registry.activeModule();
#if defined(__APPLE__) || defined(WIN32)
    QVERIFY(module != nullptr);
    QVERIFY(!module->isFallback());
    QVERIFY(module->matchesHostPlatform());
    QVERIFY(registry.activeCapabilities() != 0);
#endif
    Q_UNUSED(module);
  }

  void builtinModulesRegisterAndSelect()
  {
    deskflow::clipboard::registerBuiltinClipboardModules();
    const auto &registry = deskflow::clipboard::PlatformClipboardModuleRegistry::instance();
    QVERIFY(registry.activeModule() != nullptr);
    const auto port = registry.createSafeFilePort(nullptr);
    QVERIFY(port != nullptr);
#if defined(__APPLE__) || defined(WIN32)
    QVERIFY(registry.activeCapabilities() != 0);
    const auto inner = registry.createFilePort(nullptr);
    QVERIFY(inner != nullptr);
    QVERIFY(inner->capabilities() == 0);
#endif
  }

  void safePortCatchesThrowingGetFilePaths()
  {
    auto safe = std::make_unique<deskflow::clipboard::SafeClipboardFilePort>(
        std::make_unique<deskflow::clipboard::ThrowingGetFilePort>()
    );
    std::vector<std::string> paths;
    QVERIFY(!safe->getFilePaths(0, paths));
    QVERIFY(paths.empty());
  }

  void safePortCatchesThrowingSetFilePromise()
  {
    auto safe = std::make_unique<deskflow::clipboard::SafeClipboardFilePort>(
        std::make_unique<deskflow::clipboard::ThrowingSetFilePort>()
    );
    QVERIFY(!safe->setFilePromise({"x"}, nullptr));
  }

  void safePortCatchesThrowingClearFilePromise()
  {
    auto safe = std::make_unique<deskflow::clipboard::SafeClipboardFilePort>(
        std::make_unique<deskflow::clipboard::ThrowingClearFilePort>()
    );
    safe->clearFilePromise();
  }

private:
  Log m_log;
};

QTEST_MAIN(ClipboardModuleRegistryTests)
#include "ClipboardModuleRegistryTests.moc"