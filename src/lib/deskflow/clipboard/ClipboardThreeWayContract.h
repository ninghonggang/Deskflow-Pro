/*
 * Deskflow-Pro — Phase 1 three-way clipboard domain contract
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Product refs: `PRO_TARGET_ARCHITECTURE.md` §3.4.1, `clipboard_lazy_transfer.md` §0 决策 3,
 * `ARCH_RECTIFY_2026-12-22.md` §3.1, `ARCH_REVIEW_2026-12-24.md` §2.
 *
 * Lanes (故障域隔离):
 * - TextEager  — INonFileClipboardSync / Text+HTML+RTF only; eager Barrier wire.
 * - ImageEager — IClipboardImageSync / Bitmap+PNG+… only; eager Barrier wire; 不得转发 Text 端口。
 * - FileLazy   — IClipboardFilePort / COFR+promise+chunk; 不得阻塞 Text/Image 同步循环。
 *
 * 禁止：单槽 `continue` 跳过另两路；IClipboardImageSync 作为 INonFileClipboardSync 别名；
 * FilePromiseFetch 同步 wait/pump；用时间窗守卫替代所有权状态机（Phase 1.2 收口）。
 */

#pragma once

namespace deskflow::clipboard {

enum class ClipboardLane : unsigned char { TextEager = 0, ImageEager = 1, FileLazy = 2 };

} // namespace deskflow::clipboard