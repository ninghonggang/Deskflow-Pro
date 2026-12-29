/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-FileCopyrightText: (C) 2012 - 2016, 2026 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2002 Chris Schoeneman
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "platform/MSWindowsClipboard.h"
#include "platform/MSWindowsComputer.h"

#include "base/Log.h"
#include "deskflow/FileClip.h"
#include "deskflow/clipboard/ClipboardLazyFileScope.h"
#include "deskflow/ipc/CoreIpc.h"
#include "platform/ClipboardImage.h"
#include "platform/MSWindowsClipboardBitmapConverter.h"
#include "platform/MSWindowsClipboardHBitmapConverter.h"
#include "platform/MSWindowsClipboardFacade.h"
#include "platform/MSWindowsClipboardHTMLConverter.h"
#include "platform/MSWindowsClipboardImageConverter.h"
#include "platform/MSWindowsClipboardRawConverter.h"
#include "platform/MSWindowsClipboardUTF16Converter.h"

#include <algorithm>
#include <cstring>
#include <functional>
#include <iterator>
#include <string>

#include <QByteArrayList>
#include <QString>

#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h> // DROPFILES (CF_HDROP payload layout)

#include <cstdint>
#include <climits>

namespace {

constexpr int64_t kHugeRasterPixelCount = INT64_MAX;

int64_t dibPixelCount(const std::string &dib)
{
  if (dib.size() < sizeof(BITMAPINFOHEADER)) {
    return kHugeRasterPixelCount;
  }
  const auto *header = reinterpret_cast<const BITMAPINFOHEADER *>(dib.data());
  if (header->biWidth <= 0) {
    return kHugeRasterPixelCount;
  }
  const auto height = static_cast<int64_t>(std::abs(static_cast<int64_t>(header->biHeight)));
  return static_cast<int64_t>(header->biWidth) * height;
}

// Read a CF_HDROP handle into a list of local paths.
std::vector<std::string> readDropFiles(HANDLE handle)
{
  std::vector<std::string> paths;
  if (handle == nullptr)
    return paths;
  const auto count = DragQueryFileW(reinterpret_cast<HDROP>(handle), 0xFFFFFFFF, nullptr, 0);
  for (UINT i = 0; i < count; ++i) {
    const auto length = DragQueryFileW(reinterpret_cast<HDROP>(handle), i, nullptr, 0);
    std::wstring buffer(length + 1, L'\0');
    if (DragQueryFileW(reinterpret_cast<HDROP>(handle), i, buffer.data(), length + 1) > 0)
      paths.push_back(QString::fromWCharArray(buffer.data(), static_cast<int>(length)).toStdString());
  }
  return paths;
}

// Build a CF_HDROP handle from local paths. Caller owns the GlobalAlloc.
HANDLE makeDropFiles(const std::vector<std::string> &paths)
{
  if (paths.empty())
    return nullptr;

  std::wstring payload;
  for (const auto &path : paths)
    payload += QString::fromStdString(path).toStdWString() + L'\0';
  payload += L'\0';

  const SIZE_T bytes = sizeof(DROPFILES) + payload.size() * sizeof(wchar_t);
  HGLOBAL handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, bytes);
  if (handle == nullptr)
    return nullptr;
  auto *drop = static_cast<DROPFILES *>(GlobalLock(handle));
  if (drop == nullptr) {
    GlobalFree(handle);
    return nullptr;
  }
  ZeroMemory(drop, bytes);
  drop->pFiles = sizeof(DROPFILES);
  drop->fWide = TRUE;
  std::memcpy(reinterpret_cast<char *>(drop) + sizeof(DROPFILES), payload.data(), payload.size() * sizeof(wchar_t));
  GlobalUnlock(handle);
  return handle;
}

// Explorer uses Shell IDList Array (not just CF_HDROP) to keep pasted items
// selected. Without it a paste from another app copies the files but leaves
// no selection, unlike a native Explorer copy/paste.
HANDLE makeShellIdList(const std::vector<std::string> &paths)
{
  if (paths.empty())
    return nullptr;

  std::vector<ITEMIDLIST *> pidls;
  pidls.reserve(paths.size());
  for (const auto &path : paths) {
    const auto wide = QString::fromUtf8(path.c_str(), static_cast<int>(path.size())).toStdWString();
    ITEMIDLIST *pidl = ILCreateFromPathW(wide.c_str());
    if (pidl == nullptr) {
      for (auto *created : pidls)
        ILFree(created);
      return nullptr;
    }
    pidls.push_back(pidl);
  }

  constexpr UINT kEmptyPidlSize = sizeof(USHORT);
  const UINT headerSize = sizeof(UINT) + static_cast<UINT>(pidls.size() + 1) * sizeof(UINT);
  UINT total = headerSize + kEmptyPidlSize;
  for (const auto *pidl : pidls)
    total += ILGetSize(pidl);

  HGLOBAL handle = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, total);
  if (handle == nullptr) {
    for (auto *pidl : pidls)
      ILFree(pidl);
    return nullptr;
  }

  auto *cidl = static_cast<CIDA *>(GlobalLock(handle));
  if (cidl == nullptr) {
    GlobalFree(handle);
    for (auto *pidl : pidls)
      ILFree(pidl);
    return nullptr;
  }
  ZeroMemory(cidl, total);
  auto *base = reinterpret_cast<char *>(cidl);
  cidl->cidl = static_cast<UINT>(pidls.size());

  UINT offset = headerSize;
  cidl->aoffset[0] = offset; // parent: empty desktop pidl
  const USHORT emptyPidl = 0;
  std::memcpy(base + offset, &emptyPidl, sizeof(emptyPidl));
  offset += kEmptyPidlSize;

  for (size_t i = 0; i < pidls.size(); ++i) {
    cidl->aoffset[i + 1] = offset;
    const UINT size = ILGetSize(pidls[i]);
    std::memcpy(base + offset, pidls[i], size);
    offset += size;
    ILFree(pidls[i]);
  }
  GlobalUnlock(handle);
  return handle;
}

UINT shellIdListFormat()
{
  static const UINT format = RegisterClipboardFormatW(L"Shell IDList Array");
  return format;
}

// Explorer often registers CF_HDROP for delayed rendering: IsClipboardFormatAvailable
// is true while GetClipboardData still returns nullptr until the owner handles
// WM_RENDERFORMAT / WM_RENDERALLFORMATS.
void renderDelayedClipboardFormats()
{
  HWND owner = GetClipboardOwner();
  if (owner == nullptr) {
    return;
  }
  if (MSWindowsComputer::isFilePromiseClipboardOwner(owner)) {
    return;
  }
  DWORD_PTR messageResult = 0;
  SendMessageTimeoutW(
      owner, WM_RENDERFORMAT, CF_HDROP, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 10000, &messageResult
  );
  SendMessageTimeoutW(owner, WM_RENDERALLFORMATS, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 10000, &messageResult);
}

// Snipaste and other tools often put a correct PNG on the clipboard (what Win
// apps paste) beside a broken full-desktop CF_DIB. PNG may be delay-rendered.
bool clipboardAdvertisesEagerImageFormat()
{
  if (IsClipboardFormatAvailable(CF_BITMAP) != FALSE || IsClipboardFormatAvailable(CF_DIB) != FALSE) {
    return true;
  }
  const UINT png = RegisterClipboardFormatW(L"PNG");
  const UINT imagePng = RegisterClipboardFormatW(L"image/png");
  const UINT jpeg = RegisterClipboardFormatW(L"image/jpeg");
  const UINT jfif = RegisterClipboardFormatW(L"JFIF");
  const CLIPFORMAT formats[] = {png, imagePng, jpeg, jfif};
  for (const CLIPFORMAT cf : formats) {
    if (cf != 0 && IsClipboardFormatAvailable(cf) != FALSE) {
      return true;
    }
  }
  return false;
}

void renderDelayedImageClipboardFormats()
{
  HWND owner = GetClipboardOwner();
  if (owner == nullptr) {
    return;
  }
  DWORD_PTR messageResult = 0;
  const UINT png = RegisterClipboardFormatW(L"PNG");
  const UINT imagePng = RegisterClipboardFormatW(L"image/png");
  const UINT jpeg = RegisterClipboardFormatW(L"image/jpeg");
  const UINT jfif = RegisterClipboardFormatW(L"JFIF");
  const CLIPFORMAT formats[] = {CF_BITMAP, CF_DIB, png, imagePng, jpeg, jfif};
  for (const CLIPFORMAT cf : formats) {
    if (cf != 0 && IsClipboardFormatAvailable(cf) != FALSE) {
      SendMessageTimeoutW(owner, WM_RENDERFORMAT, cf, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 10000, &messageResult);
    }
  }
  SendMessageTimeoutW(owner, WM_RENDERALLFORMATS, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 10000, &messageResult);
}

std::string readClipboardBytesViaOle(CLIPFORMAT cf)
{
  if (cf == 0) {
    return {};
  }
  const HRESULT init = OleInitialize(nullptr);
  const bool uninitOle = init == S_OK || init == S_FALSE;
  std::string bytes;
  IDataObject *dataObj = nullptr;
  if (FAILED(OleGetClipboard(&dataObj)) || dataObj == nullptr) {
    if (uninitOle) {
      OleUninitialize();
    }
    return bytes;
  }

  FORMATETC fmt{};
  fmt.cfFormat = static_cast<CLIPFORMAT>(cf);
  fmt.ptd = nullptr;
  fmt.dwAspect = DVASPECT_CONTENT;
  fmt.lindex = -1;
  fmt.tymed = TYMED_HGLOBAL;

  STGMEDIUM medium{};
  if (SUCCEEDED(dataObj->GetData(&fmt, &medium)) && medium.tymed == TYMED_HGLOBAL && medium.hGlobal != nullptr) {
    const auto *src = static_cast<const char *>(GlobalLock(medium.hGlobal));
    if (src != nullptr) {
      bytes.assign(src, GlobalSize(medium.hGlobal));
      GlobalUnlock(medium.hGlobal);
    }
    ReleaseStgMedium(&medium);
  }
  dataObj->Release();
  if (uninitOle) {
    OleUninitialize();
  }
  return bytes;
}

// CF_HDROP via IDataObject (Explorer delayed render often ignores WM_RENDERFORMAT).
std::vector<std::string> readClipboardFilePathsViaOle()
{
  std::vector<std::string> paths;
  const HRESULT init = OleInitialize(nullptr);
  const bool uninitOle = init == S_OK || init == S_FALSE;
  IDataObject *dataObj = nullptr;
  if (FAILED(OleGetClipboard(&dataObj)) || dataObj == nullptr) {
    if (uninitOle) {
      OleUninitialize();
    }
    return paths;
  }

  FORMATETC fmt{};
  fmt.cfFormat = static_cast<CLIPFORMAT>(CF_HDROP);
  fmt.ptd = nullptr;
  fmt.dwAspect = DVASPECT_CONTENT;
  fmt.lindex = -1;
  fmt.tymed = TYMED_HGLOBAL;

  STGMEDIUM medium{};
  if (SUCCEEDED(dataObj->GetData(&fmt, &medium)) && medium.tymed == TYMED_HGLOBAL && medium.hGlobal != nullptr) {
    paths = readDropFiles(medium.hGlobal);
    ReleaseStgMedium(&medium);
  }
  dataObj->Release();
  if (uninitOle) {
    OleUninitialize();
  }
  return paths;
}

// Clipboard must already be open. Tries CF_HDROP (after delayed render) then Shell IDList Array.
std::vector<std::string> readClipboardFilePathsWhileOpen()
{
  HANDLE handle = GetClipboardData(CF_HDROP);
  if (handle == nullptr && IsClipboardFormatAvailable(CF_HDROP) != FALSE) {
    renderDelayedClipboardFormats();
    handle = GetClipboardData(CF_HDROP);
  }
  auto paths = readDropFiles(handle);
  if (!paths.empty()) {
    return paths;
  }

  const UINT idListFormat = shellIdListFormat();
  if (IsClipboardFormatAvailable(idListFormat) == FALSE) {
    return paths;
  }
  handle = GetClipboardData(idListFormat);
  if (handle == nullptr) {
    return paths;
  }
  auto *cidl = static_cast<CIDA *>(GlobalLock(handle));
  if (cidl == nullptr) {
    return paths;
  }
  const char *base = reinterpret_cast<const char *>(cidl);
  for (UINT i = 0; i < cidl->cidl; ++i) {
    const auto *pidl = reinterpret_cast<LPCITEMIDLIST>(base + cidl->aoffset[i + 1]);
    wchar_t wide[MAX_PATH] = {};
    if (SHGetPathFromIDListW(pidl, wide) != FALSE) {
      paths.push_back(QString::fromWCharArray(wide).toStdString());
    }
  }
  GlobalUnlock(handle);
  return paths;
}

std::vector<std::string> readClipboardFilePathsAny(HWND window)
{
  auto paths = readClipboardFilePathsViaOle();
  if (!paths.empty()) {
    return paths;
  }
  if (!OpenClipboard(window)) {
    return {};
  }
  paths = readClipboardFilePathsWhileOpen();
  CloseClipboard();
  return paths;
}

} // namespace

//
// MSWindowsClipboard
//

UINT MSWindowsClipboard::s_ownershipFormat = 0;

MSWindowsClipboard::MSWindowsClipboard(HWND window)
    : m_window(window),
      m_time(0),
      m_facade(new MSWindowsClipboardFacade()),
      m_deleteFacade(true)
{
  // add converters, most desired first
  m_converters.push_back(new MSWindowsClipboardUTF16Converter);

  // apps look for image files under the standard names, and qt apps under the mime type
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"PNG", IClipboard::Format::PNG));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/png", IClipboard::Format::PNG));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"JFIF", IClipboard::Format::JPEG));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/jpeg", IClipboard::Format::JPEG));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/webp", IClipboard::Format::WebP));
  m_converters.push_back(new MSWindowsClipboardRawConverter(CF_TIFF, IClipboard::Format::TIFF));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/tiff", IClipboard::Format::TIFF));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"GIF", IClipboard::Format::GIF));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/gif", IClipboard::Format::GIF));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"image/svg+xml", IClipboard::Format::SVG));

  // Snipaste: CF_BITMAP is the cropped capture; CF_DIB is often a full virtual-screen canvas.
  m_converters.push_back(new MSWindowsClipboardHBitmapConverter);
  m_converters.push_back(new MSWindowsClipboardBitmapConverter);
  m_converters.push_back(new MSWindowsClipboardImageConverter(L"image/bmp", "BMP"));

  m_converters.push_back(new MSWindowsClipboardHTMLConverter);
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"Rich Text Format", IClipboard::Format::RTF));
  m_converters.push_back(new MSWindowsClipboardRawConverter(L"text/rtf", IClipboard::Format::RTF));
}

MSWindowsClipboard::~MSWindowsClipboard()
{
  clearConverters();

  // dependency injection causes confusion over ownership, so we need
  // logic to decide whether or not we delete the facade. there must
  // be a more elegant way of doing this.
  if (m_deleteFacade)
    delete m_facade;
}

void MSWindowsClipboard::setFacade(IMSWindowsClipboardFacade &facade)
{
  delete m_facade;
  m_facade = &facade;
  m_deleteFacade = false;
}

bool MSWindowsClipboard::emptyUnowned()
{
  LOG_DEBUG("empty clipboard");

  // empty the clipboard (and take ownership)
  if (!EmptyClipboard()) {
    // unable to cause this in integ tests, but this error has never
    // actually been reported by users.
    LOG_WARN("failed to grab clipboard");
    return false;
  }

  return true;
}

bool MSWindowsClipboard::empty()
{
  if (!emptyUnowned()) {
    return false;
  }

  // mark clipboard as being owned by deskflow
  HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 1);
  if (nullptr == SetClipboardData(getOwnershipFormat(), data)) {
    LOG_WARN("failed to set clipboard data");
    GlobalFree(data);
    return false;
  }

  return true;
}

void MSWindowsClipboard::add(Format format, const std::string &data)
{
  if (format == IClipboard::Format::FileList) {
    const auto paths = deskflow::fileclip::stage(data);
    HANDLE handle = makeDropFiles(paths);
    if (handle != nullptr)
      m_facade->write(handle, CF_HDROP);
    HANDLE shellIdList = makeShellIdList(paths);
    if (shellIdList != nullptr)
      m_facade->write(shellIdList, shellIdListFormat());
    return;
  }

  // exit early if there is no data to prevent spurious "failed to convert clipboard data" errors
  if (data.empty()) {
    LOG_DEBUG("not adding 0 bytes to clipboard format: %d", format);
    return;
  }

  // apps look for a file under different names, so it goes under all of them
  const bool writeEveryConverter = isFile(format);
  bool isSucceeded = false;
  for (auto *converter : m_converters) {
    if (converter->getFormat() == format && (!isSucceeded || writeEveryConverter)) {
      HANDLE win32Data = converter->fromIClipboard(data);
      if (win32Data != nullptr) {
        const auto size = formatSize(data.size());
        LOG_DEBUG("adding to clipboard, format: %d, size: %s", format, size.constData());
        m_facade->write(win32Data, converter->getWin32Format());
        isSucceeded = true;
      } else {
        LOG_DEBUG("failed to convert clipboard data to platform format");
      }
    }
  }

  if (!isSucceeded) {
    LOG_DEBUG("missed clipboard data convert for format: %d", format);
  }

  // paint and office only paste bitmaps
  const auto *imageFormat = deskflow::ClipboardImage::qtFormat(format);
  if (isSucceeded && imageFormat != nullptr && !IsClipboardFormatAvailable(CF_DIB)) {
    const auto dib = deskflow::ClipboardImage::imageToDib(QByteArray::fromStdString(data), imageFormat);
    if (!dib.isEmpty())
      add(Format::Bitmap, dib.toStdString());
  }
}

bool MSWindowsClipboard::open(Time time) const
{
  LOG_DEBUG("open clipboard");

  // The clipboard is a global mutex on Windows. Explorer holds it while
  // rendering a file copy, which can take far longer than a few milliseconds.
  // A too-short retry window makes grab() see an empty clipboard and send a
  // 4-byte no-format payload that wipes the peer's clipboard.
  static const int kMaxRetries = 20;
  static const int kRetryDelayMs = 25;

  const HWND owner =
      (m_window != nullptr && IsWindow(m_window)) ? m_window : nullptr;

  for (int i = 0; i < kMaxRetries; ++i) {
    if (OpenClipboard(owner)) {
      std::scoped_lock lock{m_mutex};
      m_time = time;
      return true;
    }

    if (i < kMaxRetries - 1) {
      LOG_DEBUG("failed to open clipboard (attempt %d/%d, error=%d), retrying", i + 1, kMaxRetries, GetLastError());
      Sleep(kRetryDelayMs);
    }
  }

  LOG_WARN(
      "failed to open clipboard after %d attempts (hwnd=%p pid=%lu): %lu", kMaxRetries, static_cast<void *>(owner),
      static_cast<unsigned long>(GetCurrentProcessId()), static_cast<unsigned long>(GetLastError())
  );
  return false;
}

void MSWindowsClipboard::close() const
{
  LOG_DEBUG("close clipboard");
  CloseClipboard();
}

IClipboard::Time MSWindowsClipboard::getTime() const
{
  std::scoped_lock lock{m_mutex};
  return m_time;
}

bool MSWindowsClipboard::has(Format format) const
{
  if (format == IClipboard::Format::FileList) {
    const bool available = IsClipboardFormatAvailable(CF_HDROP) != FALSE;
    LOG_DEBUG("file clip: CF_HDROP available=%d, formats=%d", available ? 1 : 0, CountClipboardFormats());
    return available;
  }
  return sourceToSend(format, std::bind_front(&MSWindowsClipboard::isAvailable, this)).has_value();
}

std::string MSWindowsClipboard::get(Format format) const
{
  if (format == IClipboard::Format::FileList) {
    if (deskflow::clipboard::ClipboardLazyFileScope::effectiveLazyFileClipboard()) {
      // The peer takes files by paste-time fetch; do not read them here.
      return {};
    }
    const auto paths = readClipboardFilePathsWhileOpen();
    if (paths.empty()) {
      HANDLE handle = GetClipboardData(CF_HDROP);
      LOG_INFO("file clip: no paths read from CF_HDROP (handle=%p, formats=%d)", handle, CountClipboardFormats());
      return {};
    }
    // Refuse an oversized file list before reading it: pulling hundreds of
    // megabytes into memory blocks the core event thread for seconds, which
    // freezes the mouse and lets the peer time the connection out.
    const auto limit = deskflow::fileclip::maxPayloadSize();
    if (limit > 0) {
      const auto total = deskflow::fileclip::measure(paths);
      if (total > limit) {
        LOG_WARN(
            "file clip: refusing to share %llu bytes, limit is %llu bytes", (unsigned long long)total, (unsigned long long)limit);
        return {};
      }
    }
    LOG_INFO("file clip: read %zu path(s) from CF_HDROP, packing", paths.size());
    return deskflow::fileclip::pack(paths);
  }
  const bool wantsImage = format == IClipboard::Format::Bitmap || IClipboard::isImageFile(format);
  if (wantsImage && clipboardAdvertisesEagerImageFormat()) {
    renderDelayedImageClipboardFormats();
  }

  const auto source = sourceToSend(format, std::bind_front(&MSWindowsClipboard::isAvailable, this));
  std::string data;
  if (source == Format::Bitmap) {
    QByteArray png;
    if (isAvailable(Format::PNG)) {
      png = QByteArray::fromStdString(read(Format::PNG));
    }
    if (png.isEmpty()) {
      const UINT pngFmt = RegisterClipboardFormatW(L"PNG");
      const UINT imagePngFmt = RegisterClipboardFormatW(L"image/png");
      png = QByteArray::fromStdString(readClipboardBytesViaOle(pngFmt));
      if (png.isEmpty()) {
        png = QByteArray::fromStdString(readClipboardBytesViaOle(imagePngFmt));
      }
    }
    if (!png.isEmpty()) {
      LOG_INFO("clipboard image: sync via native PNG (%s)", formatSize(static_cast<size_t>(png.size())).constData());
    }
    if (png.isEmpty() && isAvailable(Format::JPEG)) {
      png = deskflow::ClipboardImage::toPng(QByteArray::fromStdString(read(Format::JPEG)), "JPEG");
      if (!png.isEmpty()) {
        LOG_INFO("clipboard image: sync via native JPEG → PNG");
      }
    }
    if (png.isEmpty()) {
      const std::string dibFromBitmap = readWin32Format(CF_BITMAP);
      const std::string dibFromDib = readWin32Format(CF_DIB);
      int64_t bestPixels = kHugeRasterPixelCount;
      const std::string *bestDib = nullptr;
      const char *bestLabel = nullptr;
      const auto consider = [&](const std::string &dib, const char *label) {
        if (dib.empty()) {
          return;
        }
        const int64_t pixels = dibPixelCount(dib);
        if (pixels < bestPixels) {
          bestPixels = pixels;
          bestDib = &dib;
          bestLabel = label;
        }
      };
      consider(dibFromBitmap, "CF_BITMAP");
      consider(dibFromDib, "CF_DIB");
      if (bestDib != nullptr) {
        png = deskflow::ClipboardImage::dibToImage(QByteArray::fromStdString(*bestDib), "PNG");
        if (!png.isEmpty()) {
          LOG_INFO(
              "clipboard image: sync encode via %s (%lld px)", bestLabel, static_cast<long long>(bestPixels)
          );
        }
      }
    }
    if (png.isEmpty()) {
      LOG_WARN("clipboard bitmap: failed to encode image for send");
    }
    data = png.toStdString();
  } else if (source) {
    data = read(*source);
    if (data.empty() && *source == Format::PNG) {
      const UINT pngFmt = RegisterClipboardFormatW(L"PNG");
      const UINT imagePngFmt = RegisterClipboardFormatW(L"image/png");
      data = readClipboardBytesViaOle(pngFmt);
      if (data.empty()) {
        data = readClipboardBytesViaOle(imagePngFmt);
      }
    }
  } else {
    LOG_WARN("clipboard has nothing to send for format: %d", format);
  }
  return data;
}

std::vector<std::string> MSWindowsClipboard::fileListPaths() const
{
  std::vector<std::string> paths = readClipboardFilePathsAny(m_window);
  if (!paths.empty()) {
    LOG_DEBUG("file clip: listed %zu path(s) for lazy offer", paths.size());
  } else {
    LOG_DEBUG("file clip: no paths listed for lazy offer");
  }
  return paths;
}

uint64_t MSWindowsClipboard::fileListSize() const
{
  if (!OpenClipboard(m_window)) {
    return 0;
  }
  const auto paths = readClipboardFilePathsWhileOpen();
  CloseClipboard();
  return deskflow::fileclip::measure(paths);
}

bool MSWindowsClipboard::fileListTooLarge() const
{
  const auto limit = deskflow::fileclip::maxPayloadSize();
  if (limit == 0)
    return false;
  const auto total = fileListSize();
  return total > 0 && total > limit;
}

bool MSWindowsClipboard::isAvailable(Format format) const
{
  for (ConverterList::const_iterator index = m_converters.begin(); index != m_converters.end(); ++index) {
    IMSWindowsClipboardConverter *converter = *index;
    if (converter->getFormat() == format) {
      if (IsClipboardFormatAvailable(converter->getWin32Format())) {
        return true;
      }
    }
  }
  return false;
}

std::string MSWindowsClipboard::read(Format format) const
{
  // an image file can be under several names, so use the first one on the clipboard
  IMSWindowsClipboardConverter *converter = nullptr;
  for (ConverterList::const_iterator index = m_converters.begin(); index != m_converters.end(); ++index) {

    converter = *index;
    if (converter->getFormat() == format && IsClipboardFormatAvailable(converter->getWin32Format())) {
      break;
    }
    converter = nullptr;
  }

  // if no converter then we don't recognize any formats
  if (converter == nullptr) {
    LOG_WARN("no converter for format %d", format);
    return std::string();
  }

  // get a handle to the clipboard data
  HANDLE win32Data = GetClipboardData(converter->getWin32Format());
  if (win32Data == nullptr) {
    // nb: can't cause this using integ tests; this is only caused when
    // the selected converter returns an invalid format -- which you
    // cannot cause using public functions.
    return std::string();
  }

  // convert
  return converter->toIClipboard(win32Data);
}

std::string MSWindowsClipboard::readWin32Format(UINT win32Format) const
{
  if (win32Format == 0 || IsClipboardFormatAvailable(win32Format) == FALSE) {
    return {};
  }
  const HANDLE win32Data = GetClipboardData(win32Format);
  if (win32Data == nullptr) {
    return {};
  }
  for (ConverterList::const_iterator index = m_converters.begin(); index != m_converters.end(); ++index) {
    IMSWindowsClipboardConverter *converter = *index;
    if (converter->getWin32Format() == win32Format) {
      return converter->toIClipboard(win32Data);
    }
  }
  return {};
}

void MSWindowsClipboard::logUnreadableFormats() const
{
  const bool readable = std::ranges::any_of(m_converters, [](const IMSWindowsClipboardConverter *converter) {
    return IsClipboardFormatAvailable(converter->getWin32Format()) != 0;
  });
  if (readable || CountClipboardFormats() == 0) {
    return;
  }

  QByteArrayList formats;
  if (open(0)) {
    UINT format = 0;
    while ((format = EnumClipboardFormats(format)) != 0) {
      wchar_t name[256];
      const int length = GetClipboardFormatNameW(format, name, static_cast<int>(std::size(name)));
      formats.append(length > 0 ? QString::fromWCharArray(name, length).toUtf8() : QByteArray::number(format));
    }
    close();
  }
  LOG_DEBUG("clipboard has no format we can read, formats: %s", formats.join(", ").constData());
}

void MSWindowsClipboard::clearConverters()
{
  for (ConverterList::iterator index = m_converters.begin(); index != m_converters.end(); ++index) {
    delete *index;
  }
  m_converters.clear();
}

bool MSWindowsClipboard::isOwnedByDeskflow()
{
  // create ownership format if we haven't yet
  if (s_ownershipFormat == 0) {
    s_ownershipFormat = RegisterClipboardFormat(TEXT("Deskflow Ownership"));
  }
  return (IsClipboardFormatAvailable(getOwnershipFormat()) != 0);
}

bool MSWindowsClipboard::stampOwnershipMarker()
{
  HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, 1);
  if (data == nullptr) {
    return false;
  }
  if (SetClipboardData(getOwnershipFormat(), data) == nullptr) {
    GlobalFree(data);
    return false;
  }
  return true;
}

UINT MSWindowsClipboard::getOwnershipFormat()
{
  // create ownership format if we haven't yet
  if (s_ownershipFormat == 0) {
    s_ownershipFormat = RegisterClipboardFormat(TEXT("Deskflow Ownership"));
  }

  // return the format
  return s_ownershipFormat;
}
