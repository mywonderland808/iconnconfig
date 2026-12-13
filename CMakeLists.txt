cmake_minimum_required(VERSION 3.21)

project(iconnconfig
    VERSION 0.5
    DESCRIPTION "Configuration utility for iConnectivity MIDI interfaces"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

option(ICONNCONFIG_ENABLE_SCREENSHOTS
       "Build the developer-only --screenshots harness" OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ALSA REQUIRED IMPORTED_TARGET alsa)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

include(cmake/Sources.cmake)

# Patched PKControls widgets, vendored so builds are reproducible and
# offline-capable. src/widgets/*.ui reference pkdial.h / pklevelmeter.h
# directly, so their directory must be on the include path.
set(PKCONTROLS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/PKControls")
set(PKCONTROLS_SOURCES
    ${PKCONTROLS_DIR}/pkdial.cpp
    ${PKCONTROLS_DIR}/pklevelmeter.cpp
    ${PKCONTROLS_DIR}/calc/dbcalc.cpp
    ${PKCONTROLS_DIR}/calc/scalecalc.cpp)
set(PKCONTROLS_HEADERS
    ${PKCONTROLS_DIR}/pkdial.h
    ${PKCONTROLS_DIR}/pklevelmeter.h
    ${PKCONTROLS_DIR}/calc/dbcalc.h
    ${PKCONTROLS_DIR}/calc/scalecalc.h)

set(SCREENSHOT_SOURCES)
if(ICONNCONFIG_ENABLE_SCREENSHOTS)
    list(APPEND SCREENSHOT_SOURCES
        src/debug/screenshottools.cpp
        src/debug/screenshottools.h)
endif()

add_executable(iconnconfig
    ${ICONNCONFIG_SOURCES}
    ${ICONNCONFIG_HEADERS}
    ${ICONNCONFIG_FORMS}
    ${ICONNCONFIG_RESOURCES}
    ${PKCONTROLS_SOURCES}
    ${PKCONTROLS_HEADERS}
    ${SCREENSHOT_SOURCES})

target_include_directories(iconnconfig PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${PKCONTROLS_DIR}
    ${PKCONTROLS_DIR}/calc)

target_link_libraries(iconnconfig PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    PkgConfig::ALSA
    PkgConfig::LIBUSB)

target_compile_definitions(iconnconfig PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    __LINUX_ALSA__
    __LINUX_SESSION_MANAGEMENT__)

if(ICONNCONFIG_ENABLE_SCREENSHOTS)
    target_compile_definitions(iconnconfig PRIVATE ICONNCONFIG_SCREENSHOTS)
endif()

# --- Install -------------------------------------------------------------
include(GNUInstallDirs)

install(TARGETS iconnconfig RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES resources/iconnconfig.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
# The desktop entry uses Icon=iconnconfig; install the 128px icon under that
# name so freedesktop icon lookup finds it.
install(FILES resources/iconnconfig-128.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps
        RENAME iconnconfig.png)
install(FILES LICENSE.md
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${PROJECT_NAME}
        RENAME copyright)

# --- Uninstall target (CMake has none by default) ------------------------
if(NOT TARGET uninstall)
    configure_file(cmake/cmake_uninstall.cmake.in
                   cmake_uninstall.cmake @ONLY)
    add_custom_target(uninstall
        COMMAND ${CMAKE_COMMAND} -P
                ${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake)
endif()

# --- CPack: distro-neutral source-free binary archives -------------------
set(CPACK_PACKAGE_NAME "iconnconfig")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Configuration utility for iConnectivity MIDI interfaces (Qt6 fork)")
set(CPACK_PACKAGE_CONTACT "Marco <mywonderland808@users.noreply.github.com>")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE.md")
set(CPACK_GENERATOR "TGZ;TZST")
include(CPack)
