/*
 * Deskflow-Pro
 */

#include "net/ClientStreamPeerHost.h"

#include "io/IStream.h"
#include "io/StreamFilter.h"
#include "net/IDataSocket.h"
#include "net/TCPSocket.h"

std::string peerIpv4FromClientStream(const deskflow::IStream *stream)
{
  const deskflow::IStream *cursor = stream;
  while (cursor != nullptr) {
    if (const auto *filter = dynamic_cast<const StreamFilter *>(cursor)) {
      cursor = filter->getStream();
      continue;
    }
    if (const auto *tcp = dynamic_cast<const TCPSocket *>(dynamic_cast<const IDataSocket *>(cursor))) {
      return tcp->peerIpv4Host();
    }
    break;
  }
  return {};
}