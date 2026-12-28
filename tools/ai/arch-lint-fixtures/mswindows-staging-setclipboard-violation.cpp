/*
 * Intentional violation for tools/ai/arch-lint.sh negative test (not compiled).
 */
void MSWindowsComputer::onFilePromiseStagingReady(LPARAM lParam)
{
  SetClipboardData(CF_HDROP, handle);
}