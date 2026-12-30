/*
 * Deskflow-Pro — MB-CL8 lazy/eager file clip session construction
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/ClipboardTypes.h"

#include <memory>
#include <string>
#include <vector>

class IEventQueue;

namespace deskflow {
class IStream;
}

namespace deskflow::fileclip {
class Receiver;
class Sender;
} // namespace deskflow::fileclip

namespace deskflow::filedrag {
struct Manifest;
}

namespace deskflow::clipboard {

class IFileClipSessionFactory
{
public:
  virtual ~IFileClipSessionFactory() = default;

  [[nodiscard]] virtual std::unique_ptr<deskflow::fileclip::Receiver> createReceiver() = 0;
  [[nodiscard]] virtual std::unique_ptr<deskflow::fileclip::Sender> createSender(
      IEventQueue *events, deskflow::IStream *stream, ClipboardID id, uint32_t seq, std::vector<std::string> paths
  ) = 0;
};

class DefaultFileClipSessionFactory final : public IFileClipSessionFactory
{
public:
  [[nodiscard]] std::unique_ptr<deskflow::fileclip::Receiver> createReceiver() override;
  [[nodiscard]] std::unique_ptr<deskflow::fileclip::Sender> createSender(
      IEventQueue *events, deskflow::IStream *stream, ClipboardID id, uint32_t seq, std::vector<std::string> paths
  ) override;
};

[[nodiscard]] IFileClipSessionFactory &fileClipSessionFactory();

} // namespace deskflow::clipboard