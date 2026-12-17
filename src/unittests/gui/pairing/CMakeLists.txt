# SPDX-FileCopyrightText: (C) 2026 Deskflow-Pro
# SPDX-License-Identifier: MIT

create_test(
  NAME PairingKeyFormatTests
  DEPENDS gui
  SOURCE PairingKeyFormatTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/gui"
)