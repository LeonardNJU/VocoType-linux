cmake_minimum_required(VERSION 3.20)
project(vocotype_desktop LANGUAGES C CXX)
if(NOT DEFINED VOCOTYPE_VERSION)
  file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../../VERSION" VOCOTYPE_VERSION)
  string(STRIP "${VOCOTYPE_VERSION}" VOCOTYPE_VERSION)
endif()

option(VOCOTYPE_BUILD_SETTINGS "Build the GTK settings center" ON)
option(VOCOTYPE_BUILD_IBUS "Build the IBus engine" ON)
option(VOCOTYPE_BUILD_RIME "Enable librime in settings and IBus" ON)

include(CTest)
include(GNUInstallDirs)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
find_package(nlohmann_json 3.10 REQUIRED)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
pkg_check_modules(PORTAUDIO REQUIRED IMPORTED_TARGET portaudio-2.0)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  pkg_check_modules(ALSA REQUIRED IMPORTED_TARGET alsa)
endif()
if(VOCOTYPE_BUILD_SETTINGS)
  pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
  pkg_check_modules(GDKX11 QUIET IMPORTED_TARGET gdk-x11-3.0)
  pkg_check_modules(X11 QUIET IMPORTED_TARGET x11)
endif()
if(VOCOTYPE_BUILD_SETTINGS OR VOCOTYPE_BUILD_IBUS OR BUILD_TESTING)
  pkg_check_modules(GDK3 REQUIRED IMPORTED_TARGET gdk-3.0)
  add_library(vocotype_desktop_hotkey src/hotkey.cpp)
  target_include_directories(vocotype_desktop_hotkey PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_features(vocotype_desktop_hotkey PUBLIC cxx_std_20)
  target_compile_options(vocotype_desktop_hotkey PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  target_link_libraries(vocotype_desktop_hotkey PUBLIC PkgConfig::GDK3)
endif()
if(VOCOTYPE_BUILD_IBUS)
  pkg_check_modules(IBUS REQUIRED IMPORTED_TARGET ibus-1.0)
endif()
if(VOCOTYPE_BUILD_RIME)
  pkg_check_modules(RIME REQUIRED IMPORTED_TARGET rime)
endif()

add_library(vocotype_desktop_common
    ../common/src/terms_yaml.cpp
    ../common/src/posix.cpp
    src/audio.cpp
    src/config.cpp
    src/fcitx_profile.cpp
    src/ipc.cpp
    src/recorder_process.cpp
    src/streaming_preview.cpp
    src/wav.cpp
)
target_include_directories(vocotype_desktop_common PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
)
target_compile_features(vocotype_desktop_common PUBLIC cxx_std_20)
target_compile_options(vocotype_desktop_common PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
target_link_libraries(vocotype_desktop_common PUBLIC Threads::Threads nlohmann_json::nlohmann_json PkgConfig::PORTAUDIO ${CMAKE_DL_LIBS})
if(TARGET PkgConfig::ALSA)
  target_compile_definitions(vocotype_desktop_common PRIVATE VOCOTYPE_HAVE_ALSA=1)
  target_link_libraries(vocotype_desktop_common PUBLIC PkgConfig::ALSA)
endif()

add_library(vocotype_settings_backend src/settings_backend.cpp)
target_include_directories(vocotype_settings_backend PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_SOURCE_DIR}/../common/include
)
target_compile_features(vocotype_settings_backend PUBLIC cxx_std_20)
target_compile_definitions(vocotype_settings_backend PRIVATE VOCOTYPE_VERSION="${VOCOTYPE_VERSION}")
target_compile_options(vocotype_settings_backend PRIVATE
  -Wall -Wextra -Wpedantic -Wconversion -Wshadow
)
target_link_libraries(vocotype_settings_backend PUBLIC
  vocotype_desktop_common CURL::libcurl
)

add_executable(vocotype-audio-recorder src/audio_recorder_main.cpp)
target_link_libraries(vocotype-audio-recorder PRIVATE vocotype_desktop_common)

add_executable(vocotype-model-manager src/model_manager_main.cpp)
target_link_libraries(vocotype-model-manager PRIVATE vocotype_desktop_common CURL::libcurl OpenSSL::Crypto)

if(VOCOTYPE_BUILD_SETTINGS)
  add_executable(vocotype-settings
    src/settings_main.cpp
    src/settings_ui.cpp
  )
  target_compile_definitions(vocotype-settings PRIVATE VOCOTYPE_VERSION="${VOCOTYPE_VERSION}")
  target_link_libraries(vocotype-settings PRIVATE vocotype_desktop_common vocotype_settings_backend vocotype_desktop_hotkey PkgConfig::GTK3 CURL::libcurl)
  if(TARGET PkgConfig::GDKX11 AND TARGET PkgConfig::X11)
    target_compile_definitions(vocotype-settings PRIVATE VOCOTYPE_HAVE_GDK_X11=1)
    target_link_libraries(vocotype-settings PRIVATE PkgConfig::GDKX11 PkgConfig::X11)
  endif()
  if(VOCOTYPE_BUILD_RIME)
    target_sources(vocotype-settings PRIVATE src/rime_session.cpp)
    target_compile_definitions(vocotype-settings PRIVATE VOCOTYPE_HAVE_RIME=1)
    target_link_libraries(vocotype-settings PRIVATE PkgConfig::RIME)
  endif()
endif()

if(VOCOTYPE_BUILD_IBUS)
  add_executable(vocotype-ibus-engine src/ibus_main.cpp src/rime_session.cpp)
  target_compile_definitions(vocotype-ibus-engine PRIVATE VOCOTYPE_VERSION="${VOCOTYPE_VERSION}")
  target_link_libraries(vocotype-ibus-engine PRIVATE vocotype_desktop_common vocotype_desktop_hotkey PkgConfig::IBUS)
  if(VOCOTYPE_BUILD_RIME)
    target_compile_definitions(vocotype-ibus-engine PRIVATE VOCOTYPE_HAVE_RIME=1)
    target_link_libraries(vocotype-ibus-engine PRIVATE PkgConfig::RIME)
  endif()
endif()

install(TARGETS vocotype-audio-recorder vocotype-model-manager RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
if(TARGET vocotype-settings)
  install(TARGETS vocotype-settings RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
if(TARGET vocotype-ibus-engine)
  install(TARGETS vocotype-ibus-engine RUNTIME DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
endif()

if(BUILD_TESTING)
  if(VOCOTYPE_BUILD_IBUS)
    add_executable(vocotype-ibus-notice-tests tests/ibus_notice_tests.cpp)
    target_include_directories(vocotype-ibus-notice-tests PRIVATE src)
    target_compile_features(vocotype-ibus-notice-tests PRIVATE cxx_std_20)
    target_link_libraries(vocotype-ibus-notice-tests PRIVATE PkgConfig::IBUS)
    add_test(NAME vocotype-ibus-notice-tests COMMAND vocotype-ibus-notice-tests)
  endif()
  if(VOCOTYPE_BUILD_RIME)
    add_executable(vocotype-rime-deploy-tests tests/rime_deploy_tests.cpp src/rime_session.cpp)
    target_link_libraries(vocotype-rime-deploy-tests PRIVATE vocotype_desktop_common PkgConfig::RIME)
    if(EXISTS "/usr/share/rime-data/default.yaml")
      add_test(NAME vocotype-rime-deploy-tests COMMAND vocotype-rime-deploy-tests)
    endif()
  endif()
  add_executable(vocotype-desktop-tests tests/desktop_tests.cpp)
  target_link_libraries(vocotype-desktop-tests PRIVATE vocotype_desktop_common vocotype_desktop_hotkey)
  add_test(NAME vocotype-desktop-tests COMMAND vocotype-desktop-tests)

  add_executable(vocotype-settings-backend-tests
    tests/settings_backend_tests.cpp
  )
  target_link_libraries(vocotype-settings-backend-tests PRIVATE
    vocotype_settings_backend
  )
  add_test(NAME vocotype-settings-backend-tests
           COMMAND vocotype-settings-backend-tests)

  add_executable(vocotype-streaming-preview-tests
    tests/streaming_preview_tests.cpp
  )
  target_link_libraries(vocotype-streaming-preview-tests PRIVATE
    vocotype_desktop_common
  )
  add_test(NAME vocotype-streaming-preview-tests
           COMMAND vocotype-streaming-preview-tests)

  add_executable(vocotype-ipc-quick-response-tests
    tests/ipc_quick_response_tests.cpp
  )
  target_link_libraries(vocotype-ipc-quick-response-tests PRIVATE
    vocotype_desktop_common
  )
  add_test(NAME vocotype-ipc-quick-response-tests
           COMMAND vocotype-ipc-quick-response-tests)

  add_executable(vocotype-fake-native-core
    tests/fake_native_core.cpp
  )
  add_executable(vocotype-ipc-core-start-tests
    tests/ipc_core_start_tests.cpp
  )
  target_link_libraries(vocotype-ipc-core-start-tests PRIVATE
    vocotype_desktop_common
  )
  add_test(NAME vocotype-ipc-core-cold-start
           COMMAND vocotype-ipc-core-start-tests
                   $<TARGET_FILE:vocotype-fake-native-core>)

  add_executable(vocotype-fake-slow-preview-recorder
    tests/fake_slow_preview_recorder.cpp
  )
  add_executable(vocotype-recorder-fast-stop-tests
    tests/recorder_process_fast_stop_tests.cpp
  )
  target_link_libraries(vocotype-recorder-fast-stop-tests PRIVATE
    vocotype_desktop_common
  )
  add_test(NAME vocotype-recorder-fast-stop
           COMMAND vocotype-recorder-fast-stop-tests
                   $<TARGET_FILE:vocotype-fake-slow-preview-recorder>)
endif()