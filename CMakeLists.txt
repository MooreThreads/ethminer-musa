cmake_minimum_required(VERSION 3.5)

include(cmake/cable/bootstrap.cmake)

include(CableBuildInfo)
include(CableBuildType)
include(CableToolchains)
include(HunterGate)

include(defaults/HunterCacheServers)

cable_configure_toolchain(DEFAULT cxx11)

set(HUNTER_CONFIGURATION_TYPES Release CACHE STRING "Build type of Hunter packages")
set(HUNTER_JOBS_NUMBER 6 CACHE STRING "Number of parallel builds used by Hunter")
HunterGate(
    URL "https://github.com/cpp-pm/hunter/archive/v0.23.320.tar.gz"
    SHA1 "9b4e732afd22f40482c11ad6342f7d336634226f"
    LOCAL
)

project(ethminer)
set(PROJECT_VERSION 0.19.0)

cable_set_build_type(DEFAULT Release CONFIGURATION_TYPES Release RelWithDebInfo)

option(ETHASHCL "Build with OpenCL mining" ON)
option(ETHASHCUDA "Build with CUDA mining" OFF)
option(ETHASHMUSA "Build with MUSA mining" ON)
option(ETHASHCPU "Build with CPU mining (only for development)" OFF)
option(ETHDBUS "Build with D-Bus support" OFF)
option(APICORE "Build with API Server support" ON)
option(BINKERN "Install AMD binary kernels" ON)
option(DEVBUILD "Log developer metrics" OFF)
option(USE_SYS_OPENCL "Build with system OpenCL" OFF)

# propagates CMake configuration options to the compiler
function(configureProject)
    if (ETHASHCL)
        add_definitions(-DETH_ETHASHCL)
    endif()
    if (ETHASHCUDA)
        add_definitions(-DETH_ETHASHCUDA)
    endif()
    if (ETHASHMUSA)
        add_definitions(-DETH_ETHASHCUDA)
        add_definitions(-DETHMINER_USE_MUSA)
    endif()
    if (ETHASHCPU)
        add_definitions(-DETH_ETHASHCPU)
    endif()
    if (ETHDBUS)
        add_definitions(-DETH_DBUS)
    endif()
    if (APICORE)
        add_definitions(-DAPI_CORE)
    endif()
    if (BINKERN)
        add_definitions(-DBIN_KERN)
    endif()
    if (DEVBUILD)
        add_definitions(-DDEV_BUILD)
    endif()
    if (USE_SYS_OPENCL)
        add_definitions(-DUSE_SYS_OPENCL)
    endif()
endfunction()

if(HUNTER_ENABLED)
    hunter_add_package(Boost COMPONENTS system filesystem thread)
    find_package(Boost CONFIG REQUIRED COMPONENTS system filesystem thread)

    hunter_add_package(jsoncpp)
    find_package(jsoncpp CONFIG REQUIRED)

    hunter_add_package(ethash)
    find_package(ethash CONFIG REQUIRED)
else()
    # Use system-installed packages when Hunter is disabled
    find_package(Boost REQUIRED COMPONENTS system filesystem thread)
    find_package(PkgConfig)
    pkg_check_modules(JSONCPP REQUIRED jsoncpp)
    # Create jsoncpp_static imported target for compatibility with Hunter-style CMakeLists
    if(NOT TARGET jsoncpp_static)
        add_library(jsoncpp_static INTERFACE IMPORTED)
        set_target_properties(jsoncpp_static PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${JSONCPP_INCLUDE_DIRS}"
            INTERFACE_LINK_LIBRARIES "${JSONCPP_LIBRARIES}"
        )
    endif()
    # OpenSSL (needed by libpoolprotocols)
    find_package(OpenSSL REQUIRED)
    # ethash needs to be built from source or installed separately
    find_package(ethash CONFIG QUIET)
    if(NOT ethash_FOUND)
        # Build ethash in-tree if not found
        include(FetchContent)
        # Disable ethash sub-project tests and benchmarks to avoid Google Benchmark dependency
        set(ETHASH_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(ETHASH_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
        set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
        # Try local cache first (for restricted-network Docker environments)
        if(EXISTS "/workspace/DREAMPlace/ethminer/build/_deps/ethash-src/CMakeLists.txt")
            FetchContent_Declare(
                ethash
                SOURCE_DIR /workspace/DREAMPlace/ethminer/build/_deps/ethash-src
            )
        else()
            FetchContent_Declare(
                ethash
                GIT_REPOSITORY https://github.com/chfast/ethash.git
                GIT_TAG v0.5.2
            )
        endif()
        FetchContent_MakeAvailable(ethash)
        # FetchContent creates targets without namespace; add aliases for compatibility
        if(TARGET ethash AND NOT TARGET ethash::ethash)
            add_library(ethash::ethash ALIAS ethash)
        endif()
        if(TARGET keccak AND NOT TARGET ethash::keccak)
            add_library(ethash::keccak ALIAS keccak)
        endif()
    endif()
endif()

configureProject()

if(APPLE)
    set(USE_SYS_OPENCL ON)
endif()

message("----------------------------------------------------------------------------")
message("-- CMake ${CMAKE_VERSION}")
message("-- Build ${CMAKE_BUILD_TYPE} / ${CMAKE_SYSTEM_NAME}")
message("----------------------------------------------------------------- components")
message("-- ETHASHCL         Build OpenCL components                      ${ETHASHCL}")
message("-- ETHASHCUDA       Build CUDA components                        ${ETHASHCUDA}")
message("-- ETHASHMUSA       Build MUSA components                        ${ETHASHMUSA}")
message("-- ETHASHCPU        Build CPU components (only for development)  ${ETHASHCPU}")
message("-- ETHDBUS          Build D-Bus components                       ${ETHDBUS}")
message("-- APICORE          Build API Server components                  ${APICORE}")
message("-- BINKERN          Install AMD binary kernels                   ${BINKERN}")
message("-- DEVBUILD         Build with dev logging                       ${DEVBUILD}")
message("-- USE_SYS_OPENCL   Build with system OpenCL                     ${USE_SYS_OPENCL}")
message("----------------------------------------------------------------------------")
message("")

include(EthCompilerSettings)
if(UNIX AND NOT APPLE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libstdc++")
endif()

cable_add_buildinfo_library(PROJECT_NAME ${PROJECT_NAME})

add_subdirectory(libdevcore)
add_subdirectory(libethcore)
add_subdirectory(libhwmon)
add_subdirectory(libpoolprotocols)

if (ETHASHCL)
    add_subdirectory(libethash-cl)
    if (BINKERN)
        add_subdirectory(libethash-cl/kernels)
    endif()
endif ()
if (ETHASHCUDA)
    add_subdirectory(libethash-cuda)
endif ()
if (ETHASHMUSA)
    add_subdirectory(libethash-musa)
endif ()
if (ETHASHCPU)
    add_subdirectory(libethash-cpu)
endif ()
if (APICORE)
    add_subdirectory(libapicore)
endif()

add_subdirectory(ethminer)


if(WIN32)
    set(CPACK_GENERATOR ZIP)
else()
    set(CPACK_GENERATOR TGZ)
endif()
set(CPACK_PACKAGE_FILE_NAME ${PROJECT_NAME})
set(CPACK_PACKAGE_CHECKSUM SHA256)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
include(CPack)
