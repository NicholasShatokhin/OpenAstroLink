cmake_minimum_required(VERSION 3.20)
project(OpenAstroSuite VERSION 0.2.10.61 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Native OpenAstroLink is the reference hardware path. Compatibility backends
# remain available for existing devices/ecosystems.
option(OAS_ENABLE_QHY "Build native OAL QHYCCD driver (requires QHYCCD SDK)" OFF)
option(OAS_ENABLE_GPHOTO2 "Enable legacy in-core Canon/libgphoto2 compatibility backend" OFF)
option(OAS_ENABLE_NATIVE_CANON "Build native OAL Canon EOS driver" OFF)
set(OAS_CANON_TRANSPORT "AUTO" CACHE STRING "Native Canon transport: AUTO, EDSDK, or GPHOTO2")
set_property(CACHE OAS_CANON_TRANSPORT PROPERTY STRINGS AUTO EDSDK GPHOTO2)
set(CANON_EDSDK_ROOT "" CACHE PATH "Canon EDSDK root")
set(CANON_EDSDK_INCLUDE_DIR "" CACHE PATH "Directory containing EDSDK.h")
set(CANON_EDSDK_LIBRARY "" CACHE FILEPATH "Canon EDSDK import/shared library")
set(CANON_EDSDK_RUNTIME_DIR "" CACHE PATH "Directory containing EDSDK runtime DLLs (Windows build-tree staging + packaging)")
option(OAS_ENABLE_NATIVE_ZWO_ASI "Build native OAL ZWO ASI camera driver (requires ZWO ASI SDK)" OFF)
option(OAS_ENABLE_NATIVE_ZWO_EAF "Build native OAL ZWO EAF focuser driver (requires ZWO EAF SDK)" OFF)
option(OAS_ENABLE_INDI "Enable built-in INDI compatibility backends (optional; native OAL drivers are the default)" OFF)
option(OAS_ENABLE_NATIVE_GEMINI "Build native OAL Gemini EAF driver" ON)
option(OAS_ENABLE_NATIVE_SKYWATCHER "Build native OAL Sky-Watcher/SynScan mount driver" ON)
option(OAS_ENABLE_NATIVE_EQDRIVE "Build native OAL EQDrive ASTEP mount driver" ON)
option(OAS_ENABLE_ASCOM_CLASSIC "Build Windows Classic ASCOM compatibility helper/backend" ON)
option(OAS_ENABLE_WEBRTC "Enable WebRTC DataChannel preview transport when libdatachannel is available" ON)
option(OAS_REQUIRE_WEBRTC "Fail configuration if WebRTC was requested but libdatachannel is unavailable" OFF)
option(OAS_BUILD_TESTS "Build lightweight tests" OFF)
option(OAS_BUILD_NATIVE_REFERENCE_DRIVERS "Build ABI-v2 native OAL reference simulator" ON)
option(OAS_BUILD_EXAMPLE_DRIVER "Build legacy ABI-v1 example plug-in" ON)
option(OAS_BUILD_GUI "Build the OpenAstroSuite Qt GUI client" ON)
option(OAS_BUILD_NODE "Build the headless openastrolink-node service" ON)
option(OAS_BUILD_HARDWARE_PROBE "Build oal-hardware-probe diagnostics utility" ON)
option(OAS_REQUIRE_MSVC "Fail configuration on Windows unless the MSVC toolchain is active" OFF)
set(OAS_QT_ROOT "" CACHE PATH "Host-native Qt prefix (auto-discovered from OAL cache when empty)")
set(OAS_VENDOR_SDK_ROOT "" CACHE PATH "Host-native vendor SDK staging root (QHY/ZWO; auto-discovered when empty)")
set(OAS_QT_HOST_PATH "" CACHE PATH "Host Qt installation used for runnable moc/rcc/uic during cross-compilation")
if(CMAKE_CROSSCOMPILING AND OAS_QT_HOST_PATH)
    set(QT_HOST_PATH "${OAS_QT_HOST_PATH}" CACHE PATH "Qt host tools path" FORCE)
    message(STATUS "OAL cross Qt host tools: ${QT_HOST_PATH}")
endif()

if(WIN32 AND OAS_REQUIRE_MSVC AND NOT MSVC)
    message(FATAL_ERROR
        "This Windows preset requires the MSVC ABI, but CMake selected '${CMAKE_CXX_COMPILER_ID}' "
        "with compiler '${CMAKE_CXX_COMPILER}'. Do not mix MinGW/Strawberry GCC with "
        "Qt MSVC2022 or vendor .lib files. Configure from an x64 MSVC developer environment "
        "or use scripts/build_windows.ps1, which loads vcvars64 automatically. Native Windows "
        "presets use Ninja with CMAKE_CXX_COMPILER=cl.exe and a dedicated *-msvc-ninja cache.")
endif()

set(OAS_EXPECT_TARGET_ARCH "" CACHE STRING "Expected target architecture guard: arm64, armhf, x86_64, or empty")
if(OAS_EXPECT_TARGET_ARCH)
    string(TOLOWER "${OAS_EXPECT_TARGET_ARCH}" _oas_expected_arch)
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _oas_target_processor)
    set(_oas_arch_ok FALSE)
    if(_oas_expected_arch STREQUAL "arm64" AND _oas_target_processor MATCHES "^(aarch64|arm64)$")
        set(_oas_arch_ok TRUE)
    elseif(_oas_expected_arch STREQUAL "armhf" AND _oas_target_processor MATCHES "^(arm|armv6.*|armv7.*|armv8l)$")
        set(_oas_arch_ok TRUE)
    elseif(_oas_expected_arch STREQUAL "x86_64" AND _oas_target_processor MATCHES "^(x86_64|amd64)$")
        set(_oas_arch_ok TRUE)
    endif()
    if(NOT _oas_arch_ok)
        message(FATAL_ERROR
            "Preset expects target architecture '${OAS_EXPECT_TARGET_ARCH}', but CMake reports "
            "CMAKE_SYSTEM_PROCESSOR='${CMAKE_SYSTEM_PROCESSOR}'. Use a native preset on the matching "
            "host or select the appropriate RPi cross-compilation preset/toolchain.")
    endif()
endif()

message(STATUS
    "OAL build target: host=${CMAKE_HOST_SYSTEM_NAME}/${CMAKE_HOST_SYSTEM_PROCESSOR}; "
    "target=${CMAKE_SYSTEM_NAME}/${CMAKE_SYSTEM_PROCESSOR}; cross=${CMAKE_CROSSCOMPILING}")

# On native Windows, bootstrap_native_dependencies.ps1 records the discovered
# per-user dependency roots in .oal/native-deps-windows-x64.json.  Import that
# record here as a fallback so raw `cmake --preset my-windows-observatory`
# behaves like scripts/build_windows.ps1.  Explicit -D / preset values still
# win; only empty/NOTFOUND cache entries are filled from the bootstrap record.
# CMAKE_PREFIX_PATH is merged because LibDataChannelConfig.cmake may need the
# sibling vcpkg package configs for OpenSSL, libjuice and usrsctp.
if(WIN32 AND NOT CMAKE_CROSSCOMPILING)
    set(_oas_native_deps_record "${CMAKE_SOURCE_DIR}/.oal/native-deps-windows-x64.json")
    if(EXISTS "${_oas_native_deps_record}")
        file(READ "${_oas_native_deps_record}" _oas_native_deps_json)

        string(JSON _oas_record_prefix ERROR_VARIABLE _oas_record_prefix_error
            GET "${_oas_native_deps_json}" CMAKE_PREFIX_PATH)
        if(_oas_record_prefix_error STREQUAL "NOTFOUND" AND _oas_record_prefix)
            string(REPLACE "\\" "/" _oas_record_prefix_cmake "${_oas_record_prefix}")
            set(_oas_merged_prefixes ${_oas_record_prefix_cmake} ${CMAKE_PREFIX_PATH})
            list(REMOVE_DUPLICATES _oas_merged_prefixes)
            set(CMAKE_PREFIX_PATH "${_oas_merged_prefixes}")
        endif()

        foreach(_oas_dep_key IN ITEMS
            OAS_QT_ROOT
            OpenCV_DIR
            LibDataChannel_DIR
            QHYCCD_INCLUDE_DIR QHYCCD_LIBRARY QHYCCD_RUNTIME_DIR QHYCCD_ROOT
            ZWO_ASI_INCLUDE_DIR ZWO_ASI_LIBRARY ZWO_ASI_RUNTIME_DIR ZWO_ASI_ROOT
            ZWO_EAF_INCLUDE_DIR ZWO_EAF_LIBRARY ZWO_EAF_RUNTIME_DIR ZWO_EAF_ROOT
            CANON_EDSDK_INCLUDE_DIR CANON_EDSDK_LIBRARY CANON_EDSDK_RUNTIME_DIR CANON_EDSDK_ROOT)
            string(JSON _oas_dep_value ERROR_VARIABLE _oas_dep_error
                GET "${_oas_native_deps_json}" "${_oas_dep_key}")
            if(_oas_dep_error STREQUAL "NOTFOUND" AND _oas_dep_value)
                string(REPLACE "\\" "/" _oas_dep_value_cmake "${_oas_dep_value}")
                if(NOT DEFINED ${_oas_dep_key} OR
                   NOT "${${_oas_dep_key}}" OR
                   "${${_oas_dep_key}}" MATCHES "-NOTFOUND$")
                    if(_oas_dep_key MATCHES "_LIBRARY$")
                        set(${_oas_dep_key} "${_oas_dep_value_cmake}" CACHE FILEPATH
                            "Imported from OpenAstroLink native dependency record" FORCE)
                    else()
                        set(${_oas_dep_key} "${_oas_dep_value_cmake}" CACHE PATH
                            "Imported from OpenAstroLink native dependency record" FORCE)
                    endif()
                endif()
            endif()
        endforeach()

        if(LibDataChannel_DIR)
            message(STATUS "OAL native dependency record: ${_oas_native_deps_record}")
            message(STATUS "OAL native WebRTC package: ${LibDataChannel_DIR}")
        endif()
    endif()
endif()

# For native builds, prefer dependencies staged by scripts/bootstrap_native_dependencies.*
# before falling back to system packages. This keeps raw `cmake --preset ...`
# useful after a one-time bootstrap and prevents an older distro Qt (for example
# Jammy 6.2.4) from winning over the OAL-managed Qt >= 6.4 cache.
if(NOT CMAKE_CROSSCOMPILING)
    set(_oas_native_arch "${CMAKE_SYSTEM_PROCESSOR}")
    string(TOLOWER "${_oas_native_arch}" _oas_native_arch)
    if(_oas_native_arch MATCHES "^(amd64|x86_64)$")
        set(_oas_native_arch "x86_64")
    elseif(_oas_native_arch MATCHES "^(aarch64|arm64)$")
        set(_oas_native_arch "arm64")
    endif()

    # A user preset may point at a managed Qt version that has not been
    # bootstrapped yet (or was removed).  Prefer an explicit/bootstrap-recorded
    # OAS_QT_ROOT, but never let a stale CMAKE_PREFIX_PATH or Qt6_DIR make the
    # configure fail with a generic find_package message.
    function(_oas_qt_prefix_is_complete _prefix _out)
        set(_ok TRUE)
        if(NOT _prefix OR NOT EXISTS "${_prefix}/lib/cmake/Qt6/Qt6Config.cmake")
            set(_ok FALSE)
        endif()
        foreach(_mod IN ITEMS Core Gui Network Widgets Concurrent SerialPort WebSockets HttpServer)
            if(_ok AND NOT EXISTS "${_prefix}/lib/cmake/Qt6${_mod}/Qt6${_mod}Config.cmake")
                set(_ok FALSE)
            endif()
        endforeach()
        set(${_out} ${_ok} PARENT_SCOPE)
    endfunction()

    if(OAS_QT_ROOT)
        file(TO_CMAKE_PATH "${OAS_QT_ROOT}" OAS_QT_ROOT)
        _oas_qt_prefix_is_complete("${OAS_QT_ROOT}" _oas_qt_root_ok)
        if(NOT _oas_qt_root_ok)
            message(STATUS "OAL configured Qt prefix is incomplete/missing; searching alternatives: ${OAS_QT_ROOT}")
            set(OAS_QT_ROOT "" CACHE PATH "Host-native Qt prefix" FORCE)
        endif()
    endif()

    # Older dependency records may not have OAS_QT_ROOT imported.  Read the
    # dedicated Qt record as a second source before scanning the filesystem.
    if(WIN32 AND NOT OAS_QT_ROOT)
        set(_oas_native_qt_record "${CMAKE_SOURCE_DIR}/.oal/native-qt-windows-x64.json")
        if(EXISTS "${_oas_native_qt_record}")
            file(READ "${_oas_native_qt_record}" _oas_native_qt_json)
            string(JSON _oas_qt_record_root ERROR_VARIABLE _oas_qt_record_error
                GET "${_oas_native_qt_json}" OAS_QT_ROOT)
            if(_oas_qt_record_error STREQUAL "NOTFOUND" AND _oas_qt_record_root)
                string(REPLACE "\\" "/" _oas_qt_record_root "${_oas_qt_record_root}")
                _oas_qt_prefix_is_complete("${_oas_qt_record_root}" _oas_qt_record_ok)
                if(_oas_qt_record_ok)
                    set(OAS_QT_ROOT "${_oas_qt_record_root}" CACHE PATH "Host-native Qt prefix" FORCE)
                endif()
            endif()
        endif()
    endif()

    if(NOT OAS_QT_ROOT)
        set(_oas_qt_candidates "")
        # Respect any valid Qt prefix already supplied by a user preset or kit.
        foreach(_oas_prefix IN LISTS CMAKE_PREFIX_PATH)
            if(_oas_prefix)
                file(TO_CMAKE_PATH "${_oas_prefix}" _oas_prefix_cmake)
                list(APPEND _oas_qt_candidates "${_oas_prefix_cmake}")
            endif()
        endforeach()
        if(DEFINED ENV{OAS_QT_ROOT})
            file(TO_CMAKE_PATH "$ENV{OAS_QT_ROOT}" _oas_env_qt_root)
            list(APPEND _oas_qt_candidates "${_oas_env_qt_root}")
        endif()
        if(DEFINED ENV{QTDIR})
            file(TO_CMAKE_PATH "$ENV{QTDIR}" _oas_env_qtdir)
            list(APPEND _oas_qt_candidates "${_oas_env_qtdir}")
        endif()
        if(WIN32)
            if(DEFINED ENV{LOCALAPPDATA})
                file(GLOB _oas_qt_managed LIST_DIRECTORIES true "$ENV{LOCALAPPDATA}/OpenAstroLink/qt/*/msvc*_64")
                list(APPEND _oas_qt_candidates ${_oas_qt_managed})
            endif()
            # Qt's directory suffix may keep the toolset family name across a
            # newer Visual Studio installation, so scan all MSVC desktop kits.
            file(GLOB _oas_qt_user LIST_DIRECTORIES true "C:/Qt/*/msvc*_64")
            list(APPEND _oas_qt_candidates ${_oas_qt_user})
        elseif(APPLE)
            file(GLOB _oas_qt_managed LIST_DIRECTORIES true "$ENV{HOME}/.local/share/openastrolink/qt/*/macos")
            file(GLOB _oas_qt_user LIST_DIRECTORIES true "$ENV{HOME}/Qt/*/macos")
            list(APPEND _oas_qt_candidates ${_oas_qt_managed} ${_oas_qt_user} "/opt/homebrew/opt/qt" "/usr/local/opt/qt")
        else()
            file(GLOB _oas_qt_managed LIST_DIRECTORIES true "$ENV{HOME}/.local/share/openastrolink/qt/*/gcc_64")
            file(GLOB _oas_qt_user LIST_DIRECTORIES true "$ENV{HOME}/Qt/*/gcc_64")
            list(APPEND _oas_qt_candidates ${_oas_qt_managed} ${_oas_qt_user})
        endif()
        list(REMOVE_DUPLICATES _oas_qt_candidates)
        list(SORT _oas_qt_candidates COMPARE NATURAL ORDER DESCENDING)
        foreach(_oas_qt_candidate IN LISTS _oas_qt_candidates)
            _oas_qt_prefix_is_complete("${_oas_qt_candidate}" _oas_qt_candidate_ok)
            if(_oas_qt_candidate_ok)
                set(OAS_QT_ROOT "${_oas_qt_candidate}" CACHE PATH "Host-native Qt prefix" FORCE)
                break()
            endif()
        endforeach()
    endif()

    if(OAS_QT_ROOT)
        _oas_qt_prefix_is_complete("${OAS_QT_ROOT}" _oas_qt_root_ok)
        if(_oas_qt_root_ok)
            list(PREPEND CMAKE_PREFIX_PATH "${OAS_QT_ROOT}")
            list(REMOVE_DUPLICATES CMAKE_PREFIX_PATH)
            set(_oas_qt6_dir "${OAS_QT_ROOT}/lib/cmake/Qt6")
            if(NOT Qt6_DIR OR NOT EXISTS "${Qt6_DIR}/Qt6Config.cmake")
                set(Qt6_DIR "${_oas_qt6_dir}" CACHE PATH "Qt6 package directory selected by OpenAstroLink" FORCE)
            endif()
            message(STATUS "OAL native Qt prefix: ${OAS_QT_ROOT}")
            message(STATUS "OAL Qt6 package: ${Qt6_DIR}")
        endif()
    endif()

    if(WIN32 AND NOT OAS_QT_ROOT)
        message(FATAL_ERROR
            "A complete native Qt >= 6.4 installation was not found. "
            "The configured CMAKE_PREFIX_PATH='${CMAKE_PREFIX_PATH}' does not contain a usable Qt6Config.cmake.\n"
            "Expected modules: Core, Gui, Network, Widgets, Concurrent, SerialPort, WebSockets, HttpServer.\n"
            "Run scripts/bootstrap_native_dependencies.cmd to rediscover/install Qt, or set OAS_QT_ROOT/Qt6_DIR explicitly.\n"
            "Quick check: dir C:\\Qt\\*\\msvc*_64\\lib\\cmake\\Qt6\\Qt6Config.cmake")
    endif()

    if(NOT OAS_VENDOR_SDK_ROOT)
        if(WIN32 AND DEFINED ENV{LOCALAPPDATA})
            set(OAS_VENDOR_SDK_ROOT "$ENV{LOCALAPPDATA}/OpenAstroLink/sdk/native/windows-x64" CACHE PATH "Host-native vendor SDK staging root" FORCE)
        elseif(APPLE)
            set(OAS_VENDOR_SDK_ROOT "$ENV{HOME}/.local/share/openastrolink/sdk/native/macos-${_oas_native_arch}" CACHE PATH "Host-native vendor SDK staging root" FORCE)
        else()
            set(OAS_VENDOR_SDK_ROOT "$ENV{HOME}/.local/share/openastrolink/sdk/native/linux-${_oas_native_arch}" CACHE PATH "Host-native vendor SDK staging root" FORCE)
        endif()
    endif()
    if(OAS_VENDOR_SDK_ROOT)
        message(STATUS "OAL native vendor SDK root: ${OAS_VENDOR_SDK_ROOT}")
    endif()
endif()

# GNU ld does not automatically search a foreign sysroot for transitive
# DT_NEEDED libraries of shared objects.  Debian/OpenCV pulls BLAS/LAPACK,
# Armadillo, ARPACK, SuperLU and libc through that transitive chain; without an
# explicit -rpath-link the WSL host linker can fall back to /usr/<triple> from
# the host cross toolchain, producing both missing BLAS symbols and glibc
# version mismatches.  Keep this link-time-only: no target runtime RPATH is
# embedded in the produced executables.
if(CMAKE_CROSSCOMPILING AND OAS_CROSS_SYSROOT)
    set(_oas_cross_link_dirs
        "${OAS_CROSS_SYSROOT}/lib/${CMAKE_LIBRARY_ARCHITECTURE}"
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}"
        # Debian's reference BLAS/LAPACK runtime SONAMEs live below these
        # alternatives-managed subdirectories.  The top-level multiarch
        # symlinks may be absolute and therefore unsafe in a foreign sysroot.
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/blas"
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/lapack"
        "${OAS_CROSS_SYSROOT}/lib"
        "${OAS_CROSS_SYSROOT}/usr/lib")
    set(_oas_cross_link_dirs_existing "")
    foreach(_oas_cross_link_dir IN LISTS _oas_cross_link_dirs)
        if(IS_DIRECTORY "${_oas_cross_link_dir}")
            list(APPEND _oas_cross_link_dirs_existing "${_oas_cross_link_dir}")
            add_link_options(
                "LINKER:-rpath-link,${_oas_cross_link_dir}"
                "-L${_oas_cross_link_dir}")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES _oas_cross_link_dirs_existing)
    message(STATUS "OAL target link search: ${_oas_cross_link_dirs_existing}")
endif()

if(CMAKE_CROSSCOMPILING AND OAS_CROSS_SYSROOT)
    message(STATUS "OAL target sysroot: ${CMAKE_SYSROOT}")
    message(STATUS "OAL target multiarch: ${CMAKE_LIBRARY_ARCHITECTURE}")
    if(Qt6_DIR)
        message(STATUS "OAL target Qt package: ${Qt6_DIR}")
    endif()
    if(OpenCV_DIR)
        message(STATUS "OAL target OpenCV package: ${OpenCV_DIR}")
    endif()

    if(NOT Qt6_DIR OR NOT EXISTS "${Qt6_DIR}/Qt6Config.cmake")
        message(FATAL_ERROR
            "Qt6Config.cmake was not found inside OAS_CROSS_SYSROOT='${OAS_CROSS_SYSROOT}'. "
            "Run scripts/bootstrap_rpi_cross.sh for this architecture, or point Qt6_DIR at "
            "the target (ARM) Qt6 CMake package directory. Do not point Qt6_DIR at host Qt; "
            "OAS_QT_HOST_PATH/QT_HOST_PATH is only for runnable host moc/rcc/uic tools.")
    endif()
endif()

# Qt 6.4 is the minimum Linux/Windows baseline because the node REST API
# uses the Qt HttpServer module, which is not available in Ubuntu 22.04's
# system Qt 6.2. Detect that common case explicitly so configure fails with
# an actionable message instead of a generic version mismatch.
find_package(Qt6 QUIET COMPONENTS Core)
if(Qt6_FOUND AND DEFINED Qt6_VERSION AND Qt6_VERSION VERSION_LESS 6.4)
    message(FATAL_ERROR
        "OpenAstroLink requires Qt >= 6.4 (detected Qt ${Qt6_VERSION}). "
        "The node REST API uses Qt6::HttpServer. Ubuntu 22.04/Jammy ships "
        "Qt 6.2.4, so installing additional Jammy Qt6 *-dev packages cannot "
        "satisfy this requirement. On Linux use the supported wrapper:\n"
        "  ./scripts/build_linux.sh my-linux-observatory --bootstrap-deps\n"
        "It installs a per-user Qt >= 6.4 through aqtinstall and leaves /usr "
        "unchanged. Alternatively use Ubuntu 24.04+ / Debian 12+ / Raspberry "
        "Pi OS Bookworm+, or point CMAKE_PREFIX_PATH/Qt6_DIR at an existing "
        "custom Qt >= 6.4.")
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Network SerialPort WebSockets HttpServer Concurrent)
if(OAS_BUILD_GUI)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
endif()
find_package(OpenCV 4 REQUIRED COMPONENTS core imgproc imgcodecs videoio calib3d)
find_package(Qt6 6.4 QUIET COMPONENTS Positioning)

set(OAS_WEBRTC_TARGET "")
set(OAS_WEBRTC_AVAILABLE OFF)
if(OAS_ENABLE_WEBRTC)
    find_package(LibDataChannel CONFIG QUIET)
    if(TARGET LibDataChannel::LibDataChannel)
        set(OAS_WEBRTC_TARGET LibDataChannel::LibDataChannel)
    elseif(TARGET LibDataChannel::LibDataChannelStatic)
        set(OAS_WEBRTC_TARGET LibDataChannel::LibDataChannelStatic)
    endif()
    if(OAS_WEBRTC_TARGET)
        set(OAS_WEBRTC_AVAILABLE ON)
        message(STATUS "OAL WebRTC preview transport: enabled (${OAS_WEBRTC_TARGET})")
    elseif(OAS_REQUIRE_WEBRTC)
        message(FATAL_ERROR "OAS_REQUIRE_WEBRTC=ON but libdatachannel was not found. Run scripts/bootstrap_native_dependencies.* or set LibDataChannel_DIR.")
    else()
        message(WARNING "libdatachannel was not found; building OALV WebSocket fallback only. WebRTC can be enabled later by installing libdatachannel >= 0.24 and reconfiguring.")
    endif()
endif()

set(OAS_CORE_SOURCES
    src/core/observatory_controller.h
    src/core/application_controller.h
    src/core/operation_manager.h
    src/algorithms/scheduler.h
    src/oal/oal_server.h
    src/oal/oal_ws_server.h
    src/oal/driver_plugin_loader.h
    src/integrations/stellarium_telescope_server.h
    src/backends/oal_native_devices.h
    src/core/settings.cpp
    src/core/equatorial_frames.cpp
    src/core/mount_geometry.cpp
    src/core/ser_writer.cpp
    src/core/equatorial_frames.h
    src/core/application_controller.cpp
    src/core/operation_manager.cpp
    src/backends/simulated_devices.cpp
    src/backends/opencv_camera.cpp
    src/backends/serial_lx200_mount.cpp
    src/backends/http_json_client.cpp
    src/backends/alpaca_devices.cpp
    src/backends/ascom_classic_mount.cpp
    src/backends/ascom_classic_mount.h
    src/backends/synscan_network_mount.cpp
    src/backends/synscan_network_mount.h
    src/backends/synscan_app_mount.cpp
    src/backends/synscan_app_mount.h
    src/backends/gemini_eaf_focuser.cpp
    src/backends/gemini_eaf_focuser.h
    src/backends/oal_client_devices.cpp
    src/backends/oal_native_devices.cpp
    src/algorithms/star_detector.cpp
    src/algorithms/star_catalog.cpp
    src/algorithms/pattern_plate_solver.cpp
    src/algorithms/astap_solver.cpp
    src/algorithms/astap_solver.h
    src/algorithms/adaptive_plate_solve.cpp
    src/algorithms/adaptive_plate_solve.h
    src/algorithms/motion_estimator.cpp
    src/algorithms/planet_detector.cpp
    src/algorithms/planet_detector.h
    src/algorithms/autofocus_engine.cpp
    src/algorithms/bright_region_detector.cpp
    src/algorithms/bright_region_detector.h
    src/algorithms/guiding_engine.cpp
    src/algorithms/polar_alignment.cpp
    src/algorithms/assisted_polar_alignment.cpp
    src/algorithms/assisted_polar_alignment.h
    src/algorithms/scheduler.cpp
    src/algorithms/neural_solver.cpp
    src/oal/oal_server.cpp
    src/oal/oal_ws_server.cpp
    src/oal/driver_plugin_loader.cpp
    src/integrations/stellarium_telescope_server.cpp
)

set(OAS_CANON_TRANSPORT_RESOLVED "")
if(OAS_ENABLE_NATIVE_CANON)
    string(TOUPPER "${OAS_CANON_TRANSPORT}" OAS_CANON_TRANSPORT_RESOLVED)
    if(OAS_CANON_TRANSPORT_RESOLVED STREQUAL "AUTO")
        if(WIN32 OR APPLE)
            set(OAS_CANON_TRANSPORT_RESOLVED "EDSDK")
        else()
            set(OAS_CANON_TRANSPORT_RESOLVED "GPHOTO2")
        endif()
    endif()
    if(NOT OAS_CANON_TRANSPORT_RESOLVED MATCHES "^(EDSDK|GPHOTO2)$")
        message(FATAL_ERROR "OAS_CANON_TRANSPORT must be AUTO, EDSDK, or GPHOTO2")
    endif()
endif()

if(OAS_ENABLE_GPHOTO2 OR (OAS_ENABLE_NATIVE_CANON AND OAS_CANON_TRANSPORT_RESOLVED STREQUAL "GPHOTO2"))
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GPHOTO2 REQUIRED libgphoto2)
endif()

# Export selected build features for packaging/diagnostics.
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/build_features.json.in
               ${CMAKE_BINARY_DIR}/build_features.json @ONLY)
install(FILES ${CMAKE_BINARY_DIR}/build_features.json DESTINATION share/OpenAstroSuite)


if(OAS_ENABLE_GPHOTO2)
    list(APPEND OAS_CORE_SOURCES src/backends/canon_camera.cpp)
endif()

if(OAS_ENABLE_INDI)
    list(APPEND OAS_CORE_SOURCES src/backends/indi_devices.cpp)
endif()

add_library(oas_core STATIC ${OAS_CORE_SOURCES})
target_include_directories(oas_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/skywatcher
    ${OpenCV_INCLUDE_DIRS}
)
target_compile_definitions(oas_core PUBLIC
    OAS_VERSION="${PROJECT_VERSION}"
    $<$<BOOL:${OAS_ENABLE_GPHOTO2}>:OAS_HAVE_GPHOTO2>
    $<$<BOOL:${OAS_ENABLE_INDI}>:OAS_HAVE_INDI>
    $<$<AND:$<BOOL:${WIN32}>,$<BOOL:${OAS_ENABLE_ASCOM_CLASSIC}>>:OAS_HAVE_ASCOM_CLASSIC>
)
target_link_libraries(oas_core PUBLIC
    Qt6::Core Qt6::Gui Qt6::Network Qt6::SerialPort Qt6::WebSockets Qt6::HttpServer Qt6::Concurrent
    ${OpenCV_LIBS}
)
if(OAS_WEBRTC_AVAILABLE)
    target_compile_definitions(oas_core PUBLIC OAS_HAVE_WEBRTC=1)
    target_link_libraries(oas_core PUBLIC ${OAS_WEBRTC_TARGET})
endif()

# Debian's OpenCV build carries a numerical dependency chain through
# Armadillo/ARPACK/SuperLU to LAPACK and BLAS.  Native builds let the dynamic
# linker discover that chain, but a cross GNU ld does not reliably follow the
# alternatives-managed SONAME links inside a foreign sysroot.  Link the two
# leaf runtime libraries explicitly, from the *target* sysroot, after OpenCV.
# Their SONAMEs remain liblapack.so.3/libblas.so.3, so no build-host path is
# embedded in the resulting ARM executable.
if(CMAKE_CROSSCOMPILING AND OAS_CROSS_SYSROOT)
    set(_oas_target_lapack_candidates
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/lapack/liblapack.so.3"
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/liblapack.so.3")
    set(_oas_target_blas_candidates
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/blas/libblas.so.3"
        "${OAS_CROSS_SYSROOT}/usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/libblas.so.3")

    foreach(_oas_candidate IN LISTS _oas_target_lapack_candidates)
        if(EXISTS "${_oas_candidate}")
            set(_oas_target_lapack "${_oas_candidate}")
            break()
        endif()
    endforeach()
    foreach(_oas_candidate IN LISTS _oas_target_blas_candidates)
        if(EXISTS "${_oas_candidate}")
            set(_oas_target_blas "${_oas_candidate}")
            break()
        endif()
    endforeach()

    if(NOT _oas_target_lapack OR NOT _oas_target_blas)
        message(FATAL_ERROR
            "Target BLAS/LAPACK runtime libraries are incomplete in OAS_CROSS_SYSROOT='${OAS_CROSS_SYSROOT}'. "
            "Run scripts/bootstrap_rpi_cross.sh again; expected liblapack.so.3 and libblas.so.3 under "
            "usr/lib/${CMAKE_LIBRARY_ARCHITECTURE}/{lapack,blas}.")
    endif()

    target_link_libraries(oas_core PUBLIC "${_oas_target_lapack}" "${_oas_target_blas}")
    message(STATUS "OAL target LAPACK: ${_oas_target_lapack}")
    message(STATUS "OAL target BLAS: ${_oas_target_blas}")
endif()

if(OAS_ENABLE_GPHOTO2)
    target_include_directories(oas_core PRIVATE ${GPHOTO2_INCLUDE_DIRS})
    target_link_directories(oas_core PRIVATE ${GPHOTO2_LIBRARY_DIRS})
    target_link_libraries(oas_core PUBLIC ${GPHOTO2_LIBRARIES})
endif()
if(TARGET Qt6::Positioning)
    target_link_libraries(oas_core PUBLIC Qt6::Positioning)
    target_compile_definitions(oas_core PUBLIC OAS_HAVE_POSITIONING)
endif()

if(OAS_BUILD_GUI)
    add_executable(OpenAstroSuite
        src/app/main.cpp
        src/gui/main_window.h
        src/gui/main_window.cpp
        src/gui/theme_manager.h
        src/gui/theme_manager.cpp
        src/gui/sky_map_widget.h
        src/gui/sky_map_widget.cpp
        src/gui/stellarium_remote_control_client.h
        src/gui/stellarium_remote_control_client.cpp
        src/core/remote_observatory_controller.h
        src/core/remote_observatory_controller.cpp
    )
    target_link_libraries(OpenAstroSuite PRIVATE oas_core Qt6::Widgets)
    install(TARGETS OpenAstroSuite RUNTIME DESTINATION bin)
endif()

if(OAS_BUILD_NODE)
    add_executable(openastrolink-node src/node/main.cpp)
    target_link_libraries(openastrolink-node PRIVATE oas_core)
    install(TARGETS openastrolink-node RUNTIME DESTINATION bin)
endif()

if(OAS_BUILD_HARDWARE_PROBE)
    add_executable(oal-hardware-probe src/tools/hardware_probe.cpp)
    target_link_libraries(oal-hardware-probe PRIVATE oas_core)
    install(TARGETS oal-hardware-probe RUNTIME DESTINATION bin)
endif()

# ---------------------------------------------------------------------------
# Native OpenAstroLink drivers (ABI v2)
# ---------------------------------------------------------------------------
set(OAL_DRIVER_BUILD_DIR "${CMAKE_BINARY_DIR}/drivers")
# The build-tree driver directory is a generated catalogue for the *current*
# configure.  Remove it on reconfigure so a driver disabled in CMake cannot
# survive as a stale DLL/manifest and be loaded by the next node run.
file(REMOVE_RECURSE "${OAL_DRIVER_BUILD_DIR}")
file(MAKE_DIRECTORY "${OAL_DRIVER_BUILD_DIR}")

function(oal_set_driver_output target)
    set_target_properties(${target} PROPERTIES
        PREFIX ""
        LIBRARY_OUTPUT_DIRECTORY "${OAL_DRIVER_BUILD_DIR}"
        RUNTIME_OUTPUT_DIRECTORY "${OAL_DRIVER_BUILD_DIR}"
        ARCHIVE_OUTPUT_DIRECTORY "${OAL_DRIVER_BUILD_DIR}")
    foreach(cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
        set_target_properties(${target} PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY_${cfg} "${OAL_DRIVER_BUILD_DIR}"
            RUNTIME_OUTPUT_DIRECTORY_${cfg} "${OAL_DRIVER_BUILD_DIR}"
            ARCHIVE_OUTPUT_DIRECTORY_${cfg} "${OAL_DRIVER_BUILD_DIR}")
    endforeach()
endfunction()

function(oal_is_microsoft_crt_dll dll_path out_var)
    get_filename_component(_oal_dll_name "${dll_path}" NAME)
    string(TOLOWER "${_oal_dll_name}" _oal_dll_name_lower)
    # Never app-local-stage Microsoft CRT/UCRT redistributables from vendor SDK
    # folders.  In particular, QHY Windows SDKs may ship msvcr90.dll/msvcp90.dll;
    # copying those beside an MSVC 2022 executable can trigger R6034/SxS loader
    # failures.  Install the appropriate Microsoft redistributable instead.
    if(_oal_dll_name_lower MATCHES "^(msvcr|msvcp|vcruntime|ucrtbase|concrt|vcamp|atl|mfc|mfcm)[0-9_]*.*\\.dll$"
       OR _oal_dll_name_lower MATCHES "^(api-ms-win-|ext-ms-win-).+\\.dll$")
        set(${out_var} TRUE PARENT_SCOPE)
    else()
        set(${out_var} FALSE PARENT_SCOPE)
    endif()
endfunction()

# Read the COFF Machine field directly from a Windows PE image.  This avoids
# trusting SDK folder names such as x64/Release: several vendor archives contain
# mixed-architecture DLLs under otherwise plausible directory names.
function(oal_windows_pe_machine dll_path out_machine out_valid)
    if(NOT EXISTS "${dll_path}")
        set(${out_machine} "missing" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()
    file(SIZE "${dll_path}" _oal_pe_size)
    if(_oal_pe_size LESS 66)
        set(${out_machine} "not-pe" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()
    file(READ "${dll_path}" _oal_mz OFFSET 0 LIMIT 2 HEX)
    string(TOLOWER "${_oal_mz}" _oal_mz)
    if(NOT _oal_mz STREQUAL "4d5a")
        set(${out_machine} "not-pe" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()
    file(READ "${dll_path}" _oal_lfanew_le OFFSET 60 LIMIT 4 HEX)
    string(SUBSTRING "${_oal_lfanew_le}" 0 2 _oal_lf_b0)
    string(SUBSTRING "${_oal_lfanew_le}" 2 2 _oal_lf_b1)
    string(SUBSTRING "${_oal_lfanew_le}" 4 2 _oal_lf_b2)
    string(SUBSTRING "${_oal_lfanew_le}" 6 2 _oal_lf_b3)
    math(EXPR _oal_pe_offset "0x${_oal_lf_b3}${_oal_lf_b2}${_oal_lf_b1}${_oal_lf_b0}")
    math(EXPR _oal_machine_offset "${_oal_pe_offset} + 4")
    math(EXPR _oal_machine_end "${_oal_machine_offset} + 2")
    if(_oal_machine_end GREATER _oal_pe_size)
        set(${out_machine} "truncated-pe" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()
    file(READ "${dll_path}" _oal_machine_le OFFSET ${_oal_machine_offset} LIMIT 2 HEX)
    string(TOLOWER "${_oal_machine_le}" _oal_machine_le)
    if(_oal_machine_le STREQUAL "6486")
        set(_oal_machine "AMD64")
    elseif(_oal_machine_le STREQUAL "4c01")
        set(_oal_machine "I386")
    elseif(_oal_machine_le STREQUAL "64aa")
        set(_oal_machine "ARM64")
    elseif(_oal_machine_le STREQUAL "c401")
        set(_oal_machine "ARMNT")
    else()
        set(_oal_machine "PE-${_oal_machine_le}")
    endif()
    set(${out_machine} "${_oal_machine}" PARENT_SCOPE)
    set(${out_valid} TRUE PARENT_SCOPE)
endfunction()

# Inspect a COFF .lib/import library with the MSVC linker/dumpbin and report
# the machine type of its members.  Unlike DLL PE inspection, .lib files are
# COFF archives and their architecture cannot be inferred from the path or file
# name.  This catches vendor SDK layouts where an x86 EAF_focuser.lib is stored
# in a plausible Release/x64-looking directory.
function(oal_windows_coff_library_machine lib_path out_machine out_valid)
    if(NOT WIN32 OR NOT EXISTS "${lib_path}")
        set(${out_machine} "missing" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()

    set(_oal_dump_tool "")
    set(_oal_dump_args)
    if(CMAKE_LINKER AND EXISTS "${CMAKE_LINKER}")
        # link.exe supports the DUMP mode and is guaranteed to match the active
        # MSVC toolchain when configuring a native Windows build.
        set(_oal_dump_tool "${CMAKE_LINKER}")
        set(_oal_dump_args /dump /headers "${lib_path}")
    else()
        find_program(_oal_dumpbin_exe NAMES dumpbin dumpbin.exe)
        if(_oal_dumpbin_exe)
            set(_oal_dump_tool "${_oal_dumpbin_exe}")
            set(_oal_dump_args /headers "${lib_path}")
        endif()
    endif()

    if(NOT _oal_dump_tool)
        set(${out_machine} "unknown-no-dump-tool" PARENT_SCOPE)
        set(${out_valid} FALSE PARENT_SCOPE)
        return()
    endif()

    execute_process(
        COMMAND "${_oal_dump_tool}" ${_oal_dump_args}
        RESULT_VARIABLE _oal_dump_rc
        OUTPUT_VARIABLE _oal_dump_out
        ERROR_VARIABLE _oal_dump_err
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_STRIP_TRAILING_WHITESPACE)
    set(_oal_dump_text "${_oal_dump_out}\n${_oal_dump_err}")
    string(TOLOWER "${_oal_dump_text}" _oal_dump_lower)

    set(_oal_has_amd64 FALSE)
    set(_oal_has_i386 FALSE)
    set(_oal_has_arm64 FALSE)
    if(_oal_dump_lower MATCHES "8664[ \\t]+machine[ \\t]+\\(x64\\)" OR
       _oal_dump_lower MATCHES "machine[ \\t]+\\(x64\\)")
        set(_oal_has_amd64 TRUE)
    endif()
    if(_oal_dump_lower MATCHES "(^|[^0-9a-f])14c[ \\t]+machine[ \\t]+\\(x86\\)" OR
       _oal_dump_lower MATCHES "machine[ \\t]+\\(x86\\)")
        set(_oal_has_i386 TRUE)
    endif()
    if(_oal_dump_lower MATCHES "aa64[ \\t]+machine[ \\t]+\\(arm64\\)" OR
       _oal_dump_lower MATCHES "machine[ \\t]+\\(arm64\\)")
        set(_oal_has_arm64 TRUE)
    endif()

    set(_oal_machine_count 0)
    foreach(_oal_found IN ITEMS _oal_has_amd64 _oal_has_i386 _oal_has_arm64)
        if(${_oal_found})
            math(EXPR _oal_machine_count "${_oal_machine_count} + 1")
        endif()
    endforeach()

    if(_oal_machine_count GREATER 1)
        set(_oal_lib_machine "MIXED")
        set(_oal_lib_valid TRUE)
    elseif(_oal_has_amd64)
        set(_oal_lib_machine "AMD64")
        set(_oal_lib_valid TRUE)
    elseif(_oal_has_i386)
        set(_oal_lib_machine "I386")
        set(_oal_lib_valid TRUE)
    elseif(_oal_has_arm64)
        set(_oal_lib_machine "ARM64")
        set(_oal_lib_valid TRUE)
    else()
        set(_oal_lib_machine "unknown-dump-output")
        set(_oal_lib_valid FALSE)
    endif()

    set(${out_machine} "${_oal_lib_machine}" PARENT_SCOPE)
    set(${out_valid} ${_oal_lib_valid} PARENT_SCOPE)
endfunction()

function(oal_expected_windows_pe_machine out_machine)
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _oal_system_processor_lower)
    if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND _oal_system_processor_lower MATCHES "^(amd64|x86_64|x64)$")
        set(_oal_expected_machine "AMD64")
    elseif(CMAKE_SIZEOF_VOID_P EQUAL 4 AND _oal_system_processor_lower MATCHES "^(x86|i[3-6]86)$")
        set(_oal_expected_machine "I386")
    elseif(_oal_system_processor_lower MATCHES "^(arm64|aarch64)$")
        set(_oal_expected_machine "ARM64")
    else()
        set(_oal_expected_machine "")
    endif()
    set(${out_machine} "${_oal_expected_machine}" PARENT_SCOPE)
endfunction()

function(oal_stage_windows_runtime runtime_dir label)
    if(NOT WIN32 OR NOT runtime_dir OR NOT IS_DIRECTORY "${runtime_dir}")
        return()
    endif()
    file(GLOB _oal_runtime_candidates CONFIGURE_DEPENDS "${runtime_dir}/*.dll" "${runtime_dir}/*.DLL")
    if(NOT _oal_runtime_candidates)
        message(WARNING "${label}: runtime directory contains no DLL files: ${runtime_dir}")
        return()
    endif()

    oal_expected_windows_pe_machine(_oal_expected_machine)

    set(_oal_runtime_dlls)
    set(_oal_skipped_crt)
    set(_oal_skipped_arch)
    foreach(_oal_dll IN LISTS _oal_runtime_candidates)
        oal_is_microsoft_crt_dll("${_oal_dll}" _oal_is_crt)
        if(_oal_is_crt)
            list(APPEND _oal_skipped_crt "${_oal_dll}")
            continue()
        endif()
        oal_windows_pe_machine("${_oal_dll}" _oal_pe_machine _oal_pe_valid)
        if(_oal_expected_machine AND _oal_pe_valid AND NOT "${_oal_pe_machine}" STREQUAL "${_oal_expected_machine}")
            list(APPEND _oal_skipped_arch "${_oal_dll} (${_oal_pe_machine})")
            message(WARNING "${label}: refusing wrong-architecture runtime DLL '${_oal_dll}' (${_oal_pe_machine}); target is ${_oal_expected_machine}")
            continue()
        elseif(NOT _oal_pe_valid)
            list(APPEND _oal_skipped_arch "${_oal_dll} (${_oal_pe_machine})")
            message(WARNING "${label}: refusing invalid/non-PE runtime file '${_oal_dll}'")
            continue()
        endif()
        list(APPEND _oal_runtime_dlls "${_oal_dll}")
    endforeach()

    # Remove stale copies before staging. QLibrary may search the plugin's own
    # directory before the executable directory, so one old x86 DLL under
    # build/.../drivers is enough to produce ERROR_BAD_EXE_FORMAT (Win32 error 193)
    # even when the correct x64 DLL exists beside the executable.
    foreach(_oal_dll IN LISTS _oal_runtime_candidates)
        get_filename_component(_oal_runtime_name "${_oal_dll}" NAME)
        file(REMOVE "${CMAKE_BINARY_DIR}/${_oal_runtime_name}")
        file(REMOVE "${OAL_DRIVER_BUILD_DIR}/${_oal_runtime_name}")
    endforeach()

    # Build-tree execution must work without manually editing PATH. Stage only
    # same-architecture vendor/device DLLs; Microsoft CRTs come from VC redist.
    if(_oal_runtime_dlls)
        file(COPY ${_oal_runtime_dlls} DESTINATION "${CMAKE_BINARY_DIR}")
        file(COPY ${_oal_runtime_dlls} DESTINATION "${OAL_DRIVER_BUILD_DIR}")
        install(FILES ${_oal_runtime_dlls} DESTINATION bin)
    endif()
    list(LENGTH _oal_runtime_dlls _oal_runtime_count)
    list(LENGTH _oal_skipped_crt _oal_skipped_count)
    list(LENGTH _oal_skipped_arch _oal_arch_skipped_count)
    if(_oal_runtime_count EQUAL 0 AND _oal_arch_skipped_count GREATER 0)
        message(FATAL_ERROR
            "${label}: runtime directory '${runtime_dir}' contains DLLs, but none match target PE machine '${_oal_expected_machine}'. "
            "Refusing to create a build that will fail at runtime with Win32 error 193 (%1 is not a valid Win32 application).")
    endif()
    message(STATUS "${label}: staged ${_oal_runtime_count} same-architecture vendor DLL(s); skipped ${_oal_skipped_count} Microsoft CRT/UCRT DLL(s), ${_oal_arch_skipped_count} wrong/invalid architecture DLL(s)")
endfunction()

# libdatachannel is linked through an import library on Windows, so its runtime
# DLLs are not copied automatically by the linker.  For build-tree execution and
# cmake --install packages, stage the complete non-CRT runtime set from the
# package prefix (datachannel.dll plus libjuice/OpenSSL transitive DLLs).  The
# per-user vcpkg bootstrap installs these into <triplet>/bin while the CMake
# package lives in <triplet>/share/libdatachannel.
if(WIN32 AND OAS_WEBRTC_AVAILABLE AND LibDataChannel_DIR)
    get_filename_component(_oas_webrtc_share_dir "${LibDataChannel_DIR}" DIRECTORY)
    get_filename_component(_oas_webrtc_prefix "${_oas_webrtc_share_dir}" DIRECTORY)
    set(_oas_webrtc_runtime_dir "${_oas_webrtc_prefix}/bin")
    if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND IS_DIRECTORY "${_oas_webrtc_prefix}/debug/bin")
        set(_oas_webrtc_runtime_dir "${_oas_webrtc_prefix}/debug/bin")
    endif()

    if(IS_DIRECTORY "${_oas_webrtc_runtime_dir}")
        file(GLOB _oas_webrtc_runtime_candidates CONFIGURE_DEPENDS
            "${_oas_webrtc_runtime_dir}/*.dll" "${_oas_webrtc_runtime_dir}/*.DLL")
        set(_oas_webrtc_runtime_dlls)
        set(_oas_webrtc_skipped_crt)
        foreach(_oas_dll IN LISTS _oas_webrtc_runtime_candidates)
            oal_is_microsoft_crt_dll("${_oas_dll}" _oas_is_crt)
            if(_oas_is_crt)
                list(APPEND _oas_webrtc_skipped_crt "${_oas_dll}")
            else()
                list(APPEND _oas_webrtc_runtime_dlls "${_oas_dll}")
            endif()
        endforeach()

        if(_oas_webrtc_runtime_dlls)
            file(COPY ${_oas_webrtc_runtime_dlls} DESTINATION "${CMAKE_BINARY_DIR}")
            install(FILES ${_oas_webrtc_runtime_dlls} DESTINATION bin)
        endif()
        list(LENGTH _oas_webrtc_runtime_dlls _oas_webrtc_runtime_count)
        list(LENGTH _oas_webrtc_skipped_crt _oas_webrtc_skipped_count)
        message(STATUS
            "WebRTC/libdatachannel: staged ${_oas_webrtc_runtime_count} runtime DLL(s) from ${_oas_webrtc_runtime_dir}; "
            "skipped ${_oas_webrtc_skipped_count} Microsoft CRT/UCRT DLL(s)")
    elseif(OAS_REQUIRE_WEBRTC)
        message(FATAL_ERROR
            "WebRTC is required but its Windows runtime directory was not found: ${_oas_webrtc_runtime_dir}. "
            "Re-run scripts/bootstrap_native_dependencies.cmd or set LibDataChannel_DIR to the vcpkg package directory.")
    else()
        message(WARNING "WebRTC runtime directory was not found: ${_oas_webrtc_runtime_dir}")
    endif()
endif()

if(OAS_BUILD_NATIVE_REFERENCE_DRIVERS)
    add_library(oal_driver_simulated SHARED drivers/reference_simulated/oal_driver_simulated.cpp)
    target_include_directories(oal_driver_simulated PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    oal_set_driver_output(oal_driver_simulated)
    configure_file(drivers/reference_simulated/oal_driver_simulated.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_simulated.manifest.json COPYONLY)
    install(TARGETS oal_driver_simulated
        RUNTIME DESTINATION lib/openastrolink/drivers
        LIBRARY DESTINATION lib/openastrolink/drivers
        ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/reference_simulated/oal_driver_simulated.manifest.json
        DESTINATION lib/openastrolink/drivers)
endif()

# Architecture-aware vendor SDK search suffixes.  Keep host/target architecture
# explicit so a multi-arch SDK tree cannot silently select an incompatible
# library (for example mac_arm64 on an Intel Mac or x64 during an ARM cross-build).
string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _oas_sdk_processor)
set(_oas_zwo_asi_suffixes lib lib64)
set(_oas_zwo_eaf_suffixes lib lib64)
set(_oas_canon_library_suffixes Library lib Lib)
if(APPLE)
    if(CMAKE_OSX_ARCHITECTURES MATCHES "(^|;)arm64(;|$)" OR _oas_sdk_processor MATCHES "^(arm64|aarch64)$")
        list(PREPEND _oas_zwo_asi_suffixes lib/mac_arm64 mac_arm64)
        list(PREPEND _oas_zwo_eaf_suffixes lib/mac_arm64 mac_arm64)
        list(PREPEND _oas_canon_library_suffixes Mac/EDSDK/Library/ARM64 EDSDK/Library/ARM64 Mac/EDSDK/Library EDSDK/Library)
    else()
        list(PREPEND _oas_zwo_asi_suffixes lib/mac_x64 mac_x64 lib/mac mac)
        list(PREPEND _oas_zwo_eaf_suffixes lib/mac_x64 mac_x64 lib/mac mac)
        list(PREPEND _oas_canon_library_suffixes Mac/EDSDK/Library/x86_64 EDSDK/Library/x86_64 Mac/EDSDK/Library EDSDK/Library)
    endif()
elseif(_oas_sdk_processor MATCHES "^(aarch64|arm64)$")
    list(PREPEND _oas_zwo_asi_suffixes lib/armv8 armv8)
    list(PREPEND _oas_zwo_eaf_suffixes lib/armv8 armv8)
    list(PREPEND _oas_canon_library_suffixes Linux/EDSDK/Library/ARM64 EDSDK/Library/ARM64)
elseif(_oas_sdk_processor MATCHES "^(arm|armv6.*|armv7.*|armv8l)$")
    list(PREPEND _oas_zwo_asi_suffixes lib/armv7 armv7 lib/armv6 armv6)
    list(PREPEND _oas_zwo_eaf_suffixes lib/armv7 armv7 lib/armv6 armv6)
    list(PREPEND _oas_canon_library_suffixes Linux/EDSDK/Library/ARM32 EDSDK/Library/ARM32)
else()
    list(PREPEND _oas_zwo_asi_suffixes lib/x64 x64)
    list(PREPEND _oas_zwo_eaf_suffixes lib/x64 x64)
    list(PREPEND _oas_canon_library_suffixes Linux/EDSDK/Library/x86_64 EDSDK/Library/x86_64 x64)
endif()

if(OAS_ENABLE_QHY)
    set(QHYCCD_ROOT "" CACHE PATH "QHYCCD SDK root")
    set(QHYCCD_INCLUDE_DIR "" CACHE PATH "Directory containing qhyccd.h")
    set(QHYCCD_LIBRARY "" CACHE FILEPATH "Exact QHYCCD SDK library path (for example /opt/qhyccd/lib/libqhy.so)")
    set(QHYCCD_RUNTIME_DIR "" CACHE PATH "QHYCCD runtime DLL/shared-library directory (Windows build-tree staging + packaging)")
    if(NOT QHYCCD_INCLUDE_DIR)
        find_path(QHYCCD_INCLUDE_DIR qhyccd.h
            HINTS ${QHYCCD_ROOT} "${OAS_VENDOR_SDK_ROOT}/qhy" ENV QHYCCD_ROOT ENV QHYCCD_INCLUDE_DIR
            PATH_SUFFIXES include usr/local/include
            REQUIRED)
    endif()
    if(NOT QHYCCD_LIBRARY)
        find_library(QHYCCD_LIBRARY NAMES qhyccd qhy
            HINTS ${QHYCCD_ROOT} "${OAS_VENDOR_SDK_ROOT}/qhy" ENV QHYCCD_ROOT
            PATH_SUFFIXES lib lib64 usr/local/lib
            REQUIRED)
    endif()
    # Do not place QHYCCD_INCLUDE_DIR on the compiler's normal include path.
    # Recent QHY Windows SDK packages ship compatibility headers named stdint.h
    # and stdint_windows.h.  With MSVC, /I <QHY sdk>/include can make the STL's
    # <cstdint> pick the vendor header instead of the CRT header, producing a
    # cascade of int64_t/std::chrono errors.  Generate one absolute-path wrapper
    # for qhyccd.h instead; quoted includes inside qhyccd.h still resolve relative
    # to the SDK directory, but the SDK directory cannot shadow standard headers.
    file(TO_CMAKE_PATH "${QHYCCD_INCLUDE_DIR}/qhyccd.h" OAL_QHYCCD_HEADER)
    if(NOT EXISTS "${OAL_QHYCCD_HEADER}")
        message(FATAL_ERROR "QHYCCD_INCLUDE_DIR does not contain qhyccd.h: ${QHYCCD_INCLUDE_DIR}")
    endif()
    set(OAL_QHY_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/qhy")
    file(MAKE_DIRECTORY "${OAL_QHY_GENERATED_INCLUDE_DIR}")
    configure_file(cmake/qhyccd_sdk_include.h.in
                   "${OAL_QHY_GENERATED_INCLUDE_DIR}/qhyccd_sdk_include.h" @ONLY)

    add_library(oal_driver_qhy SHARED drivers/qhy/oal_driver_qhy.cpp)
    target_include_directories(oal_driver_qhy PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${OAL_QHY_GENERATED_INCLUDE_DIR})
    if(MSVC)
        target_compile_definitions(oal_driver_qhy PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    target_link_libraries(oal_driver_qhy PRIVATE ${QHYCCD_LIBRARY})
    if(UNIX AND NOT APPLE AND QHYCCD_LIBRARY MATCHES "\\.a$")
        find_package(Threads REQUIRED)
        find_library(OAL_QHY_USB_LIBRARY NAMES usb-1.0 REQUIRED)
        target_link_libraries(oal_driver_qhy PRIVATE ${OAL_QHY_USB_LIBRARY} Threads::Threads ${CMAKE_DL_LIBS})
        message(STATUS "OAL QHY static SDK: ${QHYCCD_LIBRARY}")
    endif()
    oal_set_driver_output(oal_driver_qhy)
    configure_file(drivers/qhy/oal_driver_qhy.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_qhy.manifest.json COPYONLY)
    install(TARGETS oal_driver_qhy
        RUNTIME DESTINATION lib/openastrolink/drivers
        LIBRARY DESTINATION lib/openastrolink/drivers
        ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/qhy/oal_driver_qhy.manifest.json
        DESTINATION lib/openastrolink/drivers)
    oal_stage_windows_runtime("${QHYCCD_RUNTIME_DIR}" "QHYCCD")
endif()

if(OAS_ENABLE_NATIVE_ZWO_ASI)
    set(ZWO_ASI_ROOT "" CACHE PATH "ZWO ASI SDK root")
    set(ZWO_ASI_INCLUDE_DIR "" CACHE PATH "Directory containing ASICamera2.h")
    set(ZWO_ASI_LIBRARY "" CACHE FILEPATH "Exact ZWO ASI SDK library path")
    set(ZWO_ASI_RUNTIME_DIR "" CACHE PATH "ZWO ASI runtime DLL/shared-library directory (Windows build-tree staging + packaging)")
    if(NOT ZWO_ASI_INCLUDE_DIR)
        find_path(ZWO_ASI_INCLUDE_DIR ASICamera2.h HINTS ${ZWO_ASI_ROOT} "${OAS_VENDOR_SDK_ROOT}/zwo/asi" ENV ZWO_ASI_ROOT ENV ZWO_ASI_INCLUDE_DIR PATH_SUFFIXES include Include libasi REQUIRED)
    endif()
    if(NOT ZWO_ASI_LIBRARY)
        find_library(ZWO_ASI_LIBRARY NAMES ASICamera2 ASICamera2.bin HINTS ${ZWO_ASI_ROOT} "${OAS_VENDOR_SDK_ROOT}/zwo/asi" ENV ZWO_ASI_ROOT
            PATH_SUFFIXES ${_oas_zwo_asi_suffixes} REQUIRED)
    endif()
    add_library(oal_driver_zwo_asi SHARED drivers/zwo_asi/oal_driver_zwo_asi.cpp)
    target_include_directories(oal_driver_zwo_asi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${ZWO_ASI_INCLUDE_DIR})
    target_link_libraries(oal_driver_zwo_asi PRIVATE ${ZWO_ASI_LIBRARY})
    oal_set_driver_output(oal_driver_zwo_asi)
    configure_file(drivers/zwo_asi/oal_driver_zwo_asi.manifest.json ${OAL_DRIVER_BUILD_DIR}/oal_driver_zwo_asi.manifest.json COPYONLY)
    install(TARGETS oal_driver_zwo_asi RUNTIME DESTINATION lib/openastrolink/drivers LIBRARY DESTINATION lib/openastrolink/drivers ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/zwo_asi/oal_driver_zwo_asi.manifest.json DESTINATION lib/openastrolink/drivers)
    oal_stage_windows_runtime("${ZWO_ASI_RUNTIME_DIR}" "ZWO ASI")
endif()

if(OAS_ENABLE_NATIVE_ZWO_EAF)
    set(ZWO_EAF_ROOT "" CACHE PATH "ZWO EAF SDK root")
    set(ZWO_EAF_INCLUDE_DIR "" CACHE PATH "Directory containing EAF_focuser.h")
    set(ZWO_EAF_LIBRARY "" CACHE FILEPATH "Exact ZWO EAF SDK library path")
    set(ZWO_EAF_RUNTIME_DIR "" CACHE PATH "ZWO EAF runtime DLL/shared-library directory (Windows build-tree staging + packaging)")
    if(NOT ZWO_EAF_INCLUDE_DIR)
        find_path(ZWO_EAF_INCLUDE_DIR EAF_focuser.h HINTS ${ZWO_EAF_ROOT} "${OAS_VENDOR_SDK_ROOT}/zwo/eaf" ENV ZWO_EAF_ROOT ENV ZWO_EAF_INCLUDE_DIR PATH_SUFFIXES include Include libasi REQUIRED)
    endif()
    if(NOT ZWO_EAF_LIBRARY)
        find_library(ZWO_EAF_LIBRARY NAMES EAF_focuser EAFFocuser EAFFocuser.bin HINTS ${ZWO_EAF_ROOT} "${OAS_VENDOR_SDK_ROOT}/zwo/eaf" ENV ZWO_EAF_ROOT
            PATH_SUFFIXES ${_oas_zwo_eaf_suffixes} REQUIRED)
    endif()
    if(WIN32)
        oal_expected_windows_pe_machine(_oas_zwo_eaf_expected_machine)
        get_filename_component(_oas_zwo_eaf_lib_name "${ZWO_EAF_LIBRARY}" NAME)
        string(TOLOWER "${_oas_zwo_eaf_lib_name}" _oas_zwo_eaf_lib_name_lower)
        oal_windows_coff_library_machine("${ZWO_EAF_LIBRARY}" _oas_zwo_eaf_lib_machine _oas_zwo_eaf_lib_valid)

        set(_oas_zwo_eaf_needs_recovery FALSE)
        if(_oas_zwo_eaf_lib_name_lower MATCHES "(^|[-_])static([-. _]|$)")
            set(_oas_zwo_eaf_needs_recovery TRUE)
            set(_oas_zwo_eaf_recovery_reason "static archive")
        elseif(_oas_zwo_eaf_expected_machine AND _oas_zwo_eaf_lib_valid AND
               NOT "${_oas_zwo_eaf_lib_machine}" STREQUAL "${_oas_zwo_eaf_expected_machine}")
            set(_oas_zwo_eaf_needs_recovery TRUE)
            set(_oas_zwo_eaf_recovery_reason "${_oas_zwo_eaf_lib_machine} import library for ${_oas_zwo_eaf_expected_machine} target")
        endif()

        if(_oas_zwo_eaf_needs_recovery)
            # Older bootstrap records can contain an x86 EAF_focuser.lib even
            # when the paired runtime DLL is AMD64. Search all plausible SDK
            # roots and accept only an import library whose COFF machine matches
            # the active target. Folder names such as Release are not evidence
            # of architecture.
            set(_oas_zwo_eaf_candidate_roots
                "${ZWO_EAF_ROOT}"
                "${OAS_VENDOR_SDK_ROOT}/zwo/eaf"
                "C:/SDK/ZWO/EAF"
                "C:/SDK/ZWO/EAF SDK")
            if(DEFINED ENV{ZWO_EAF_ROOT} AND NOT "$ENV{ZWO_EAF_ROOT}" STREQUAL "")
                list(APPEND _oas_zwo_eaf_candidate_roots "$ENV{ZWO_EAF_ROOT}")
            endif()
            get_filename_component(_oas_zwo_eaf_current_dir "${ZWO_EAF_LIBRARY}" DIRECTORY)
            list(APPEND _oas_zwo_eaf_candidate_roots "${_oas_zwo_eaf_current_dir}")
            list(REMOVE_DUPLICATES _oas_zwo_eaf_candidate_roots)

            set(_oas_zwo_eaf_candidates)
            foreach(_oas_zwo_eaf_root IN LISTS _oas_zwo_eaf_candidate_roots)
                if(_oas_zwo_eaf_root AND IS_DIRECTORY "${_oas_zwo_eaf_root}")
                    file(GLOB_RECURSE _oas_zwo_eaf_root_candidates CONFIGURE_DEPENDS
                        "${_oas_zwo_eaf_root}/EAF_focuser.lib"
                        "${_oas_zwo_eaf_root}/EAFFocuser.lib")
                    list(APPEND _oas_zwo_eaf_candidates ${_oas_zwo_eaf_root_candidates})
                endif()
            endforeach()
            list(REMOVE_DUPLICATES _oas_zwo_eaf_candidates)

            set(_oas_zwo_eaf_import_library "")
            set(_oas_zwo_eaf_import_runtime "")
            # Prefer candidates that already live beside a same-architecture
            # runtime DLL, then fall back to any machine-correct import library.
            foreach(_oas_zwo_eaf_candidate IN LISTS _oas_zwo_eaf_candidates)
                get_filename_component(_oas_zwo_eaf_candidate_name "${_oas_zwo_eaf_candidate}" NAME)
                string(TOLOWER "${_oas_zwo_eaf_candidate_name}" _oas_zwo_eaf_candidate_name_lower)
                if(_oas_zwo_eaf_candidate_name_lower MATCHES "(^|[-_])static([-. _]|$)")
                    continue()
                endif()
                oal_windows_coff_library_machine("${_oas_zwo_eaf_candidate}" _oas_zwo_eaf_candidate_machine _oas_zwo_eaf_candidate_valid)
                if(NOT _oas_zwo_eaf_candidate_valid OR
                   (_oas_zwo_eaf_expected_machine AND NOT "${_oas_zwo_eaf_candidate_machine}" STREQUAL "${_oas_zwo_eaf_expected_machine}"))
                    continue()
                endif()

                get_filename_component(_oas_zwo_eaf_candidate_dir "${_oas_zwo_eaf_candidate}" DIRECTORY)
                set(_oas_zwo_eaf_candidate_runtime "")
                foreach(_oas_zwo_eaf_runtime_name IN ITEMS EAF_focuser.dll EAFFocuser.dll)
                    if(EXISTS "${_oas_zwo_eaf_candidate_dir}/${_oas_zwo_eaf_runtime_name}")
                        oal_windows_pe_machine("${_oas_zwo_eaf_candidate_dir}/${_oas_zwo_eaf_runtime_name}" _oas_zwo_eaf_runtime_machine _oas_zwo_eaf_runtime_valid)
                        if(_oas_zwo_eaf_runtime_valid AND
                           (NOT _oas_zwo_eaf_expected_machine OR "${_oas_zwo_eaf_runtime_machine}" STREQUAL "${_oas_zwo_eaf_expected_machine}"))
                            set(_oas_zwo_eaf_candidate_runtime "${_oas_zwo_eaf_candidate_dir}")
                            break()
                        endif()
                    endif()
                endforeach()

                if(_oas_zwo_eaf_candidate_runtime)
                    set(_oas_zwo_eaf_import_library "${_oas_zwo_eaf_candidate}")
                    set(_oas_zwo_eaf_import_runtime "${_oas_zwo_eaf_candidate_runtime}")
                    break()
                elseif(NOT _oas_zwo_eaf_import_library)
                    set(_oas_zwo_eaf_import_library "${_oas_zwo_eaf_candidate}")
                endif()
            endforeach()

            if(_oas_zwo_eaf_import_library)
                set(ZWO_EAF_LIBRARY "${_oas_zwo_eaf_import_library}" CACHE FILEPATH
                    "Exact ZWO EAF SDK import library path" FORCE)
                if(_oas_zwo_eaf_import_runtime)
                    set(ZWO_EAF_RUNTIME_DIR "${_oas_zwo_eaf_import_runtime}" CACHE PATH
                        "ZWO EAF runtime directory paired with import library" FORCE)
                endif()
                message(STATUS
                    "ZWO EAF: replaced ${_oas_zwo_eaf_recovery_reason} with ${_oas_zwo_eaf_expected_machine} DLL import library: ${ZWO_EAF_LIBRARY}")
            else()
                message(FATAL_ERROR
                    "ZWO EAF Windows library '${ZWO_EAF_LIBRARY}' is ${_oas_zwo_eaf_recovery_reason}, and no ${_oas_zwo_eaf_expected_machine} DLL import library was found. "
                    "Use the SDK import library matching the target architecture (normally .../Windows/x64/Release/EAF_focuser.lib for AMD64).")
            endif()
        elseif(_oas_zwo_eaf_lib_valid)
            message(STATUS "ZWO EAF: verified import-library machine ${_oas_zwo_eaf_lib_machine}: ${ZWO_EAF_LIBRARY}")
        else()
            message(WARNING
                "ZWO EAF: could not inspect import-library machine for '${ZWO_EAF_LIBRARY}'. The linker will provide the final ABI check.")
        endif()
    endif()
    add_library(oal_driver_zwo_eaf SHARED drivers/zwo_eaf/oal_driver_zwo_eaf.cpp)
    target_include_directories(oal_driver_zwo_eaf PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${ZWO_EAF_INCLUDE_DIR})
    target_link_libraries(oal_driver_zwo_eaf PRIVATE ${ZWO_EAF_LIBRARY})
    oal_set_driver_output(oal_driver_zwo_eaf)
    configure_file(drivers/zwo_eaf/oal_driver_zwo_eaf.manifest.json ${OAL_DRIVER_BUILD_DIR}/oal_driver_zwo_eaf.manifest.json COPYONLY)
    install(TARGETS oal_driver_zwo_eaf RUNTIME DESTINATION lib/openastrolink/drivers LIBRARY DESTINATION lib/openastrolink/drivers ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/zwo_eaf/oal_driver_zwo_eaf.manifest.json DESTINATION lib/openastrolink/drivers)
    oal_stage_windows_runtime("${ZWO_EAF_RUNTIME_DIR}" "ZWO EAF")
endif()

if(OAS_ENABLE_NATIVE_CANON)
    if(OAS_CANON_TRANSPORT_RESOLVED STREQUAL "EDSDK")
        if(NOT CANON_EDSDK_INCLUDE_DIR)
            find_path(CANON_EDSDK_INCLUDE_DIR EDSDK.h
                HINTS ${CANON_EDSDK_ROOT} ENV CANON_EDSDK_ROOT ENV CANON_EDSDK_INCLUDE_DIR
                PATH_SUFFIXES Header include Include EDSDK/Header
                              Linux/EDSDK/Header Mac/EDSDK/Header Windows/EDSDK/Header REQUIRED)
        endif()
        if(NOT CANON_EDSDK_LIBRARY)
            find_library(CANON_EDSDK_LIBRARY NAMES EDSDK edsdk
                HINTS ${CANON_EDSDK_ROOT} ENV CANON_EDSDK_ROOT
                PATH_SUFFIXES ${_oas_canon_library_suffixes} REQUIRED)
        endif()

        # Canon ships x86 and x64 trees with identical DLL names.  Treat the
        # import library and runtime DLL directory as one ABI/version pair.
        # In particular, EDSDK_64/Library/EDSDK.lib must use the sibling
        # EDSDK_64/Dll runtime, never Windows/EDSDK/Dll from the x86 tree.
        if(WIN32 AND CANON_EDSDK_LIBRARY)
            get_filename_component(_oas_canon_import_dir "${CANON_EDSDK_LIBRARY}" DIRECTORY)
            get_filename_component(_oas_canon_arch_root "${_oas_canon_import_dir}" DIRECTORY)
            oal_expected_windows_pe_machine(_oas_canon_expected_machine)
            foreach(_oas_canon_dll_leaf IN ITEMS Dll DLL dll)
                set(_oas_canon_paired_runtime "${_oas_canon_arch_root}/${_oas_canon_dll_leaf}")
                set(_oas_canon_primary_dll "${_oas_canon_paired_runtime}/EDSDK.dll")
                if(EXISTS "${_oas_canon_primary_dll}")
                    oal_windows_pe_machine("${_oas_canon_primary_dll}" _oas_canon_runtime_machine _oas_canon_runtime_valid)
                    if(_oas_canon_runtime_valid AND
                       (NOT _oas_canon_expected_machine OR
                        "${_oas_canon_runtime_machine}" STREQUAL "${_oas_canon_expected_machine}"))
                        if(NOT "${CANON_EDSDK_RUNTIME_DIR}" STREQUAL "${_oas_canon_paired_runtime}")
                            message(STATUS
                                "Canon EDSDK: pairing import library '${CANON_EDSDK_LIBRARY}' with same-SDK runtime '${_oas_canon_paired_runtime}' (${_oas_canon_runtime_machine}); replacing stale/mismatched CANON_EDSDK_RUNTIME_DIR='${CANON_EDSDK_RUNTIME_DIR}'")
                        else()
                            message(STATUS
                                "Canon EDSDK: verified import-library/runtime pair: ${_oas_canon_paired_runtime} (${_oas_canon_runtime_machine})")
                        endif()
                        set(CANON_EDSDK_RUNTIME_DIR "${_oas_canon_paired_runtime}" CACHE PATH
                            "Directory containing EDSDK runtime DLLs (paired with CANON_EDSDK_LIBRARY)" FORCE)
                        break()
                    endif()
                endif()
            endforeach()
        endif()

        add_library(oal_driver_canon SHARED drivers/canon/oal_driver_canon_edsdk.cpp)
        target_include_directories(oal_driver_canon PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include ${CANON_EDSDK_INCLUDE_DIR})
        target_link_libraries(oal_driver_canon PRIVATE ${CANON_EDSDK_LIBRARY} Qt6::Core Qt6::Gui)
        target_compile_definitions(oal_driver_canon PRIVATE OAL_CANON_TRANSPORT_EDSDK=1)
    elseif(OAS_CANON_TRANSPORT_RESOLVED STREQUAL "GPHOTO2")
        find_package(JPEG REQUIRED)
        add_library(oal_driver_canon SHARED drivers/canon/oal_driver_canon.cpp)
        target_include_directories(oal_driver_canon PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include ${GPHOTO2_INCLUDE_DIRS})
        target_link_directories(oal_driver_canon PRIVATE ${GPHOTO2_LIBRARY_DIRS})
        target_compile_options(oal_driver_canon PRIVATE ${GPHOTO2_CFLAGS_OTHER})
        target_link_libraries(oal_driver_canon PRIVATE ${GPHOTO2_LIBRARIES} JPEG::JPEG)
        target_compile_definitions(oal_driver_canon PRIVATE OAL_CANON_TRANSPORT_GPHOTO2=1)
    endif()
    oal_set_driver_output(oal_driver_canon)
    configure_file(drivers/canon/oal_driver_canon.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_canon.manifest.json COPYONLY)
    install(TARGETS oal_driver_canon
        RUNTIME DESTINATION lib/openastrolink/drivers
        LIBRARY DESTINATION lib/openastrolink/drivers
        ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/canon/oal_driver_canon.manifest.json DESTINATION lib/openastrolink/drivers)
    if(OAS_CANON_TRANSPORT_RESOLVED STREQUAL "EDSDK")
        oal_stage_windows_runtime("${CANON_EDSDK_RUNTIME_DIR}" "Canon EDSDK")
    endif()
endif()


if(OAS_ENABLE_NATIVE_GEMINI)
    add_library(oal_driver_gemini SHARED
        drivers/gemini/oal_driver_gemini.cpp
        drivers/gemini/myfocuserpro2_protocol.h)
    target_include_directories(oal_driver_gemini PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/drivers/gemini)
    target_link_libraries(oal_driver_gemini PRIVATE Qt6::Core Qt6::SerialPort)
    oal_set_driver_output(oal_driver_gemini)
    configure_file(drivers/gemini/oal_driver_gemini.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_gemini.manifest.json COPYONLY)
    install(TARGETS oal_driver_gemini RUNTIME DESTINATION lib/openastrolink/drivers LIBRARY DESTINATION lib/openastrolink/drivers ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/gemini/oal_driver_gemini.manifest.json DESTINATION lib/openastrolink/drivers)
endif()

if(OAS_ENABLE_NATIVE_SKYWATCHER)
    add_library(oal_driver_skywatcher SHARED
        drivers/skywatcher/oal_driver_skywatcher.cpp
        drivers/skywatcher/synscan_protocol.h
        drivers/skywatcher/motor_controller_protocol.h)
    target_include_directories(oal_driver_skywatcher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/drivers/skywatcher)
    target_link_libraries(oal_driver_skywatcher PRIVATE Qt6::Core Qt6::SerialPort)
    oal_set_driver_output(oal_driver_skywatcher)
    configure_file(drivers/skywatcher/oal_driver_skywatcher.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_skywatcher.manifest.json COPYONLY)
    install(TARGETS oal_driver_skywatcher RUNTIME DESTINATION lib/openastrolink/drivers LIBRARY DESTINATION lib/openastrolink/drivers ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/skywatcher/oal_driver_skywatcher.manifest.json DESTINATION lib/openastrolink/drivers)
endif()

if(OAS_ENABLE_NATIVE_EQDRIVE)
    add_library(oal_driver_eqdrive SHARED
        drivers/eqdrive/oal_driver_eqdrive.cpp
        drivers/skywatcher/motor_controller_protocol.h)
    target_include_directories(oal_driver_eqdrive PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/drivers/eqdrive)
    target_link_libraries(oal_driver_eqdrive PRIVATE Qt6::Core Qt6::SerialPort)
    oal_set_driver_output(oal_driver_eqdrive)
    configure_file(drivers/eqdrive/oal_driver_eqdrive.manifest.json
                   ${OAL_DRIVER_BUILD_DIR}/oal_driver_eqdrive.manifest.json COPYONLY)
    install(TARGETS oal_driver_eqdrive RUNTIME DESTINATION lib/openastrolink/drivers LIBRARY DESTINATION lib/openastrolink/drivers ARCHIVE DESTINATION lib/openastrolink/drivers)
    install(FILES drivers/eqdrive/oal_driver_eqdrive.manifest.json DESTINATION lib/openastrolink/drivers)
endif()

if(WIN32 AND OAS_ENABLE_ASCOM_CLASSIC)
    add_executable(oas-ascom-host tools/ascom_host/main.cpp)
    target_link_libraries(oas-ascom-host PRIVATE Qt6::Core ole32 oleaut32)
    set_target_properties(oas-ascom-host PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
    if(TARGET OpenAstroSuite)
        add_dependencies(OpenAstroSuite oas-ascom-host)
    endif()
    if(TARGET openastrolink-node)
        add_dependencies(openastrolink-node oas-ascom-host)
    endif()
    install(TARGETS oas-ascom-host RUNTIME DESTINATION bin)
endif()

# Legacy ABI-v1 example retained only as a migration/conformance fixture.
if(OAS_BUILD_EXAMPLE_DRIVER)
    add_library(oal_sim_driver SHARED examples/oal_sim_driver.cpp)
    target_include_directories(oal_sim_driver PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(oal_sim_driver PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON PREFIX "" OUTPUT_NAME "oal_sim_driver")
    install(TARGETS oal_sim_driver RUNTIME DESTINATION plugins LIBRARY DESTINATION plugins ARCHIVE DESTINATION plugins)
endif()

install(DIRECTORY config docs schemas DESTINATION share/OpenAstroSuite)
install(FILES packaging/systemd/openastrolink-node.service.in packaging/systemd/openastrolink-node.env.example packaging/systemd/openastrolink-indi.service DESTINATION share/OpenAstroSuite/systemd)
install(FILES packaging/indi/indi-drivers.conf.example DESTINATION share/OpenAstroSuite/indi)
install(FILES packaging/linux/openastrosuite-local.desktop DESTINATION share/applications)

if(OAS_BUILD_TESTS)
    enable_testing()
    add_executable(oal-native-protocol-smoke tests/native_protocol_smoke.cpp)
    target_include_directories(oal-native-protocol-smoke PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers/gemini
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers/skywatcher
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers/eqdrive)
    target_link_libraries(oal-native-protocol-smoke PRIVATE Qt6::Core)
    add_test(NAME oal-native-protocol-smoke COMMAND oal-native-protocol-smoke)
    add_executable(oal-adaptive-plate-solve-smoke tests/adaptive_plate_solve_smoke.cpp)
    target_link_libraries(oal-adaptive-plate-solve-smoke PRIVATE oas_core)
    add_test(NAME oal-adaptive-plate-solve-smoke COMMAND oal-adaptive-plate-solve-smoke)
    add_executable(oal-equatorial-frames-smoke tests/equatorial_frames_smoke.cpp)
    target_link_libraries(oal-equatorial-frames-smoke PRIVATE oas_core)
    add_test(NAME oal-equatorial-frames-smoke COMMAND oal-equatorial-frames-smoke)
    add_executable(oal-mount-geometry-smoke tests/mount_geometry_smoke.cpp)
    target_link_libraries(oal-mount-geometry-smoke PRIVATE oas_core)
    add_test(NAME oal-mount-geometry-smoke COMMAND oal-mount-geometry-smoke)
    add_executable(oal-bright-region-smoke tests/bright_region_smoke.cpp)
    target_link_libraries(oal-bright-region-smoke PRIVATE oas_core)
    add_test(NAME oal-bright-region-smoke COMMAND oal-bright-region-smoke)
    add_executable(oal-star-detector-noise-smoke tests/star_detector_noise_smoke.cpp)
    target_link_libraries(oal-star-detector-noise-smoke PRIVATE oas_core)
    add_test(NAME oal-star-detector-noise-smoke COMMAND oal-star-detector-noise-smoke)
endif()
