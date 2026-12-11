# SPDX-FileCopyrightText: (C) 2024 Chris Rizzitello <sithlord48@gmail.com>
# SPDX-License-Identifier: MIT

# HACK This is set when the files is included so its the real path
# calling CMAKE_CURRENT_LIST_DIR after include would return the wrong scope var
set(MY_DIR ${CMAKE_CURRENT_LIST_DIR})
set(OSX_BUNDLE ${BUILD_OSX_BUNDLE})

set(OS_STRING "macos-${BUILD_ARCHITECTURE}")

if (OSX_BUNDLE)
  set(_app "\${CMAKE_INSTALL_PREFIX}/${CMAKE_PROJECT_PROPER_NAME}.app")
  if (APPLE_CODESIGN_DEV)
    install(CODE "execute_process(COMMAND
      \"${DEPLOYQT}\" \"${_app}\"
      -hardened-runtime -timestamp \"-codesign=${APPLE_CODESIGN_DEV}\"
      COMMAND_ERROR_IS_FATAL ANY
    )")
  else()
    install(CODE "
      execute_process(COMMAND \"${DEPLOYQT}\" \"${_app}\" -no-codesign COMMAND_ERROR_IS_FATAL ANY)
      execute_process(COMMAND /usr/bin/codesign --force --deep --sign - \"${_app}\" COMMAND_ERROR_IS_FATAL ANY)
    ")
  endif()
  unset(_app)
  set(CPACK_PACKAGE_ICON "${MY_DIR}/dmg-volume.icns")
  set(CPACK_DMG_BACKGROUND_IMAGE "${MY_DIR}/dmg-background.tiff")
  set(CPACK_DMG_DS_STORE_SETUP_SCRIPT "${MY_DIR}/generate_ds_store.applescript")
  set(CPACK_DMG_VOLUME_NAME "${CMAKE_PROJECT_PROPER_NAME}")
  set(CPACK_DMG_SLA_USE_RESOURCE_FILE_LICENSE ON)
  set(CPACK_GENERATOR "DragNDrop")
endif()
