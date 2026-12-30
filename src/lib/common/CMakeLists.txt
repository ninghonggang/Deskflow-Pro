# SPDX-FileCopyrightText: (C) 2024 - 2025 Chris Rizzitello <sithlord48@gmail.com>
# SPDX-License-Identifier: MIT

set(CORE_BINARY "${CMAKE_PROJECT_NAME}-core")
if(WIN32)
  string(APPEND CORE_BINARY ".exe")
endif()

configure_file(Constants.h.in Constants.h @ONLY)
# DESKFLOW_RUNTIME_ID is set in root CMakeLists.txt (IPC / GUI single-instance keys).
configure_file(VersionInfo.h.in VersionInfo.h @ONLY)

add_library(common STATIC
  Action.cpp
  Action.h
  Coordinate.h
  Enums.h
  ExitCodes.h
  Hotkey.cpp
  Hotkey.h
  I18N.h
  I18N.cpp
  KeyModifierID.h
  KeyboardModifier.h
  KeySequence.h
  KeySequence.cpp
  LogLevel.h
  NetworkProtocol.h
  PlatformInfo.h
  Settings.h
  Settings.cpp
  MeshWireHooks.cpp
  MeshWireHooks.h
  MeshLayoutWireHooks.cpp
  MeshLayoutWireHooks.h
  adapters/MeshLayoutNotifyAdapter.cpp
  adapters/MeshLayoutNotifyAdapter.h
  adapters/QtLocalAddressProbe.cpp
  adapters/QtLocalAddressProbe.h
  adapters/PeerReachabilityProbe.cpp
  adapters/PeerReachabilityProbe.h
  MeshOutboundInstanceLock.cpp
  MeshOutboundInstanceLock.h
  adapters/MeshPeerDiscoveryDnsResolve.cpp
  adapters/MeshPeerDiscoveryDnsResolve.h
  adapters/SettingsLayoutStore.cpp
  adapters/SettingsLayoutStore.h
  adapters/SettingsLayoutPeerInference.cpp
  adapters/SettingsLayoutPeerInference.h
  adapters/SettingsMeshGroupSource.cpp
  adapters/SettingsMeshGroupSource.h
  adapters/SettingsMeshGroupConfigSource.cpp
  adapters/SettingsMeshGroupConfigSource.h
  adapters/SettingsMeshStrategySelector.cpp
  adapters/SettingsMeshStrategySelector.h
  adapters/SettingsPeerEndpointStore.cpp
  adapters/SettingsPeerEndpointStore.h
  adapters/PeerEndpointAccess.cpp
  adapters/PeerEndpointAccess.h
  adapters/SettingsPeerMonitorCatalogStore.cpp
  adapters/SettingsPeerMonitorCatalogStore.h
  QSettingsProxy.cpp
  QSettingsProxy.h
  UrlConstants.h
  ${CMAKE_CURRENT_BINARY_DIR}/Constants.h
  ${CMAKE_CURRENT_BINARY_DIR}/VersionInfo.h
)

target_link_libraries(common PUBLIC Qt6::Core Qt6::Network)

target_include_directories(common
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/src/lib>
    $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/src/lib>
)
