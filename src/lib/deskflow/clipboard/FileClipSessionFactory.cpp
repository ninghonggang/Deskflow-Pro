/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/IFileClipSessionFactory.h"

#include "deskflow/FileClipboard.h"

namespace deskflow::clipboard {

std::unique_ptr<deskflow::fileclip::Receiver> DefaultFileClipSessionFactory::createReceiver()
{
  return std::make_unique<deskflow::fileclip::Receiver>();
}

std::unique_ptr<deskflow::fileclip::Sender> DefaultFileClipSessionFactory::createSender(
    IEventQueue *events, deskflow::IStream *stream, const ClipboardID id, const uint32_t seq, std::vector<std::string> paths
)
{
  return std::make_unique<deskflow::fileclip::Sender>(events, stream, id, seq, std::move(paths));
}

IFileClipSessionFactory &fileClipSessionFactory()
{
  static DefaultFileClipSessionFactory factory;
  return factory;
}

} // namespace deskflow::clipboard