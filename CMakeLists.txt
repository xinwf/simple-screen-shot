# Upper bound keeps new policies enabled on CMake 4.x (which dropped
# compatibility with < 3.5 and warns otherwise) while still configuring with
# the 3.16 shipped by the Ubuntu 20.04 build baseline.
cmake_minimum_required(VERSION 3.16...4.2)
project(SimpleScreenShot VERSION 1.0.7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo pangocairo fontconfig)
pkg_check_modules(X11_DEPS REQUIRED IMPORTED_TARGET x11 xext xtst xfixes)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0)

# Third-party C libraries compiled fully as C++20.
file(GLOB_RECURSE THIRD_PARTY_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/quirc/*.cpp"
)
set_source_files_properties(${THIRD_PARTY_SOURCES} PROPERTIES
    COMPILE_DEFINITIONS "QUIRC_MAX_REGIONS=65534"
    COMPILE_OPTIONS "-Wno-sign-compare;-Wno-missing-field-initializers;-Wno-maybe-uninitialized;-Wno-unused-variable"
)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

if(NOT APP_SOURCES)
    message(FATAL_ERROR "No application sources found")
endif()

add_executable(screencapture
    ${THIRD_PARTY_SOURCES}
    ${APP_SOURCES}
)

target_include_directories(screencapture PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
# Vendored third-party headers are pulled in as system headers (-isystem) so
# warnings inside them (e.g. nlohmann/json's std::is_pod deprecation on GCC 13)
# are not reported against our own translation units.
target_include_directories(screencapture SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/quirc
)

target_compile_options(screencapture PRIVATE
    -Wall -Wextra -Wno-unused-parameter
)

target_compile_definitions(screencapture PRIVATE SC_APP_VERSION="${PROJECT_VERSION}")

target_link_options(screencapture PRIVATE
    -static-libgcc
    -static-libstdc++
)

target_link_libraries(screencapture PRIVATE
    PkgConfig::GTK3
    PkgConfig::CAIRO
    PkgConfig::X11_DEPS
    PkgConfig::GIO
    pthread
    ${CMAKE_DL_LIBS}
)

# Runtime resources: copy assets next to the executable output.
add_custom_command(TARGET screencapture POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:screencapture>/assets
    COMMENT "Syncing assets to build output"
)

# ---------------------------------------------------------------------------
# Unit tests for the pure-logic modules (no X11/GTK required). Run with:
#   cmake --build build && cd build && ctest
# ---------------------------------------------------------------------------
enable_testing()
add_executable(sc_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_long_stitcher.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/media/long_stitcher.cpp
)
target_include_directories(sc_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
# Keep asserts alive in Release (-U NDEBUG), otherwise the tests no-op.
target_compile_options(sc_tests PRIVATE -Wall -Wextra -Wno-unused-parameter -UNDEBUG)
add_test(NAME long_stitcher COMMAND sc_tests)

add_executable(sc_core_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_core.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/config_manager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/i18n.cpp
)
target_include_directories(sc_core_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(sc_core_tests SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party)
target_compile_options(sc_core_tests PRIVATE -Wall -Wextra -Wno-unused-parameter -UNDEBUG)
target_link_libraries(sc_core_tests PRIVATE
    PkgConfig::GIO
)
add_test(NAME core_tests COMMAND sc_core_tests)

# OCR plugin tests need only Python's standard library. Python remains an
# optional runtime dependency: when absent, C++ still falls back to tesseract.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME ocr_plugin
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_ocr_plugin.py)
endif()

add_executable(sc_ocr_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_ocr_runner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/media/ocr_runner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/image_surface.cpp
)
target_include_directories(sc_ocr_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(sc_ocr_tests PRIVATE -Wall -Wextra -Wno-unused-parameter -UNDEBUG)
target_link_libraries(sc_ocr_tests PRIVATE PkgConfig::GIO PkgConfig::CAIRO)
add_test(NAME ocr_runner COMMAND sc_ocr_tests)

# ---------------------------------------------------------------------------
# Debian (.deb) packaging via CPack. Only used by `make install` / `cpack`;
# the normal development build above is completely unaffected.
#
# Usage:
#   cmake -S . -B build && cmake --build build
#   cpack -G DEB --config build/CPackConfig.cmake
# (or simply: cd build && make package)
#
# Install layout (FHS):
#   /usr/bin/screencapture
#   /usr/share/simplescreenshot/assets/...
#   /usr/share/applications/simplescreenshot.desktop
#   /usr/share/pixmaps/simplescreenshot.png
# ---------------------------------------------------------------------------
set(APP_ID "simplescreenshot")

include(GNUInstallDirs)
install(TARGETS screencapture RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/${APP_ID}/assets
        PATTERN "__pycache__" EXCLUDE
        PATTERN "*.pyc" EXCLUDE)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/packaging/${APP_ID}.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.png
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/pixmaps
        RENAME ${APP_ID}.png)

# Menu icon: the original logo.png. It is installed as
# /usr/share/pixmaps/simplescreenshot.png (above) and GTK's legacy pixmaps
# fallback resolves the .desktop Icon=simplescreenshot to it.

# Toolbar icon font as a system font. The app registers the bundled assets
# copy per-process at startup (FontRegistry + FcConfigAppFontAddFile), but a
# long-lived process can lose sight of that app-font registration when the
# system font environment changes underneath it (e.g. another package
# upgrade regenerating fontconfig caches), which renders the toolbar icons
# as random CJK/tofu glyphs until restart. Installing the same .ttf into the
# fontconfig-visible system tree keeps the "icon" family permanently
# available; postinst/postrm keep the cache in step.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/assets/iconfont.ttf
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/fonts/truetype/${APP_ID})

# Debian policy doc files: copyright, compressed changelog and man page.
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/packaging/copyright
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/${APP_ID})
find_program(GZIP_TOOL gzip)
if(GZIP_TOOL)
    execute_process(COMMAND ${GZIP_TOOL} -9n -c ${CMAKE_CURRENT_SOURCE_DIR}/packaging/changelog
                    OUTPUT_FILE ${CMAKE_CURRENT_BINARY_DIR}/changelog.gz)
    execute_process(COMMAND ${GZIP_TOOL} -9n -c ${CMAKE_CURRENT_SOURCE_DIR}/packaging/screencapture.1
                    OUTPUT_FILE ${CMAKE_CURRENT_BINARY_DIR}/screencapture.1.gz)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/changelog.gz
            DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/${APP_ID}
            RENAME changelog.Debian.gz)
    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/screencapture.1.gz
            DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
else()
    message(WARNING "gzip not found: changelog/man page will be omitted from the deb")
endif()

set(CPACK_PACKAGE_NAME ${APP_ID})
set(CPACK_PACKAGE_VENDOR "xinwf")
set(CPACK_PACKAGE_CONTACT "xinwf <xinwf18@gmail.com>")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Simple screenshot tool for X11 (GTK3)")
set(CPACK_PACKAGE_DESCRIPTION
    "Lightweight screenshot utility for X11 desktops: region capture with
  annotation (arrow, rect, ellipse, line, text, mosaic, numbering),
  pinned screenshots, long screenshot stitching, QR code scanning,
  OCR text recognition and screen recording.")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
# Debian package revision: bump whenever the packaged content changes
# (features, icons, docs, install layout) so apt treats it as an upgrade of
# the same upstream version instead of skipping an identical package.
# Revision 2 covers the packaging/release-only change described in
# packaging/changelog (upstream version stays 1.0.7).
#
# The Depends list of a package is generated from the build host
# (dpkg-shlibdeps), and Ubuntu renamed many runtime libraries in the 24.10
# time_t transition (libgtk-3-0 -> libgtk-3-0t64, libglib2.0-0 ->
# libglib2.0-0t64, ...). A package built on the 20.04 baseline therefore has
# unsatisfiable dependencies on 26.04, so each supported baseline is built and
# published separately. SC_PACKAGE_DISTRO only tags that build in the package
# revision (and thus in the file name); empty keeps the historical name:
#   simplescreenshot_<ver>-2_amd64.deb             (default, 20.04 baseline)
#   simplescreenshot_<ver>-2ubuntu26.04_amd64.deb  (-DSC_PACKAGE_DISTRO=ubuntu26.04)
set(SC_PACKAGE_DISTRO "" CACHE STRING
    "Distribution tag appended to the Debian package revision, e.g. ubuntu26.04 (empty: no tag)")
if(SC_PACKAGE_DISTRO AND NOT SC_PACKAGE_DISTRO MATCHES "^[A-Za-z0-9.+~]+$")
    message(FATAL_ERROR
        "SC_PACKAGE_DISTRO='${SC_PACKAGE_DISTRO}' is not a valid Debian revision part "
        "(allowed: letters, digits, '.', '+', '~')")
endif()
set(CPACK_DEBIAN_PACKAGE_RELEASE "2${SC_PACKAGE_DISTRO}")
set(CPACK_STRIP_FILES ON)
# Debian-standard directory permissions (lintian: non-standard-dir-perm).
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE
    GROUP_READ GROUP_EXECUTE
    WORLD_READ WORLD_EXECUTE)
# Exact per-library Depends computed from the packaged binary (dpkg-shlibdeps).
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Optional runtime helpers, all shipped as Recommends (not hard Depends):
# OCR shells out to tesseract (chi_sim+eng), screen recording shells out to
# ffmpeg, and xclip persists clipboard images without a clipboard manager.
# Each feature checks its helper at use time and shows a "missing
# dependency" dialog instead of failing silently. QR decoding needs no
# external package (quirc is vendored in third_party/).
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS
    "ffmpeg, xclip, tesseract-ocr, tesseract-ocr-chi-sim, libappindicator3-1")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/postinst;\
${CMAKE_CURRENT_SOURCE_DIR}/packaging/prerm;\
${CMAKE_CURRENT_SOURCE_DIR}/packaging/postrm")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_GENERATOR "DEB")

include(CPack)
