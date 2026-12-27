cmake_minimum_required(VERSION 3.20)

set(ZETA_AGENT_VERSION_FILE "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
if(NOT EXISTS "${ZETA_AGENT_VERSION_FILE}")
    message(FATAL_ERROR "zeta_agent VERSION file not found: ${ZETA_AGENT_VERSION_FILE}")
endif()

file(STRINGS "${ZETA_AGENT_VERSION_FILE}" ZETA_AGENT_VERSION_RAW LIMIT_COUNT 1)
string(STRIP "${ZETA_AGENT_VERSION_RAW}" ZETA_AGENT_VERSION_RAW)
if(NOT ZETA_AGENT_VERSION_RAW MATCHES "^v([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
    message(FATAL_ERROR
        "Invalid zeta_agent VERSION value: ${ZETA_AGENT_VERSION_RAW}\n"
        "Expected format: vX.Y.Z, for example v0.1.0."
    )
endif()
set(ZETA_AGENT_PROJECT_VERSION "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}")

project(zeta_agent VERSION ${ZETA_AGENT_PROJECT_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ZETA_AGENT_BUILD_TESTS "Build zeta_agent tests" ON)

set(ZETA_CMAKE_UTIL_DIR "" CACHE PATH "Path to zeta_forge/cmake_util")
if(NOT ZETA_CMAKE_UTIL_DIR AND DEFINED ENV{ZETAX_ROOT})
    set(_zeta_cmake_util_from_workspace "$ENV{ZETAX_ROOT}/zeta_forge/cmake_util")
    if(EXISTS "${_zeta_cmake_util_from_workspace}/common.cmake")
        set(ZETA_CMAKE_UTIL_DIR
            "${_zeta_cmake_util_from_workspace}"
            CACHE PATH "Path to zeta_forge/cmake_util" FORCE
        )
    endif()
endif()

if(ZETA_CMAKE_UTIL_DIR AND EXISTS "${ZETA_CMAKE_UTIL_DIR}/common.cmake")
    include("${ZETA_CMAKE_UTIL_DIR}/common.cmake")
endif()

include("${CMAKE_INSTALL_PREFIX}/lib/cmake/zeta_deps/ForgePackages.cmake")
forge_find_package(zpp 2.0.0)

add_subdirectory(src)

if(ZETA_AGENT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
