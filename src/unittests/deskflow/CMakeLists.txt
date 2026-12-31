# SPDX-FileCopyrightText: (C) 2025 Deskflow Developers
# SPDX-License-Identifier: MIT

create_test(
  NAME ServerDiscoveryTests
  DEPENDS app
  LIBS arch base io mt net platform server client
  SOURCE ServerDiscoveryTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

if(WIN32)
  set(extra_libs arch base io platform version mt)
endif()

create_test(
  NAME MeshConnectionStrategyRegistryTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshConnectionStrategyRegistryTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ScreenCatalogCodecTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ScreenCatalogCodecTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MeshLayoutSyncPolicyTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshLayoutSyncPolicyTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME LayoutBroadcastServiceTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE LayoutBroadcastServiceTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MeshLayoutMeshRowTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshLayoutMeshRowTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MeshLayoutSyncApplyTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshLayoutSyncApplyTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME Barrier19PeerHandshakeTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE Barrier19PeerHandshakeTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MeshOrchestratorTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshOrchestratorTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MeshInputOwnershipTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MeshInputOwnershipTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME SwitchConditionTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE SwitchConditionTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME MacWindowBoundsTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE MacWindowBoundsTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME InputSwitchHintCodecTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE InputSwitchHintCodecTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME DiscoveryGroupKeyValidatorTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE DiscoveryGroupKeyValidatorTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME HostStateBroadcastTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE HostStateBroadcastTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ServerConfigLayoutCompilerTests
  DEPENDS app
  LIBS arch base io gui ${extra_libs}
  SOURCE ServerConfigLayoutCompilerTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ServerClipboardIdleSyncTests
  DEPENDS server
  LIBS arch base ${extra_libs}
  SOURCE ServerClipboardIdleSyncTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME PairingGroupKeyTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE PairingGroupKeyTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME PeerEndpointServiceTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE PeerEndpointServiceTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardChunksTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardChunksTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME FileClipTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE FileClipTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME FileClipboardTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE FileClipboardTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardOwnershipTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardOwnershipTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardThreeWayIsolationTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardThreeWayIsolationTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardLaneSlotUpdateTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardLaneSlotUpdateTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME AsyncFilePromiseTests
  DEPENDS app
  LIBS arch base io mt ${extra_libs}
  SOURCE AsyncFilePromiseTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME InputOwnershipServiceTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE InputOwnershipServiceTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME SwitchPolicyTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE SwitchPolicyTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardCapabilityTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardCapabilityTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardCtDomainTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardCtDomainTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardAsyncFileFetchPortTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardAsyncFileFetchPortTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardLazyFileScopeTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardLazyFileScopeTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME ClipboardModuleRegistryTests
  DEPENDS app
  LIBS arch base io ${extra_libs}
  SOURCE ClipboardModuleRegistryTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME IKeyStateTests
  DEPENDS app
  LIBS arch base ${extra_libs}
  SOURCE IKeyStateTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME KeyMapTests
  DEPENDS app
  LIBS arch base ${extra_libs}
  SOURCE KeyMapTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME KeyStateTests
  DEPENDS app
  LIBS arch base mt ${extra_libs}
  SOURCE KeyStateTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

create_test(
  NAME KeyboardLayoutManagerTests
  DEPENDS app
  LIBS arch base ${extra_libs}
  SOURCE KeyboardLayoutManagerTests.cpp
  WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
)

if(BUILD_X11_SUPPORT)
  create_test(
    NAME XkbLayoutParserTests
    DEPENDS app
    LIBS arch base ${extra_libs}
    SOURCE XkbLayoutParserTests.cpp
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/src/lib/deskflow"
  )
endif()

