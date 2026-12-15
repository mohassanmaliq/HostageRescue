cmake_minimum_required(VERSION 3.21)
project(HostageRescue LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. Check for a locally installed SFML 3 compatible with the active toolchain
if(MSVC)
    # Ignore MinGW/MSYS2 paths on PATH when compiling with MSVC
    find_package(SFML 3 COMPONENTS Graphics Window System QUIET
        PATHS "C:/SFML"
        NO_DEFAULT_PATH
    )
else()
    set(SFML_SEARCH_HINTS "C:/SFML")
    if(MINGW)
        list(APPEND SFML_SEARCH_HINTS "C:/msys64/ucrt64" "C:/msys64/mingw64")
    endif()
    find_package(SFML 3 COMPONENTS Graphics Window System QUIET HINTS ${SFML_SEARCH_HINTS})
endif()

if(SFML_FOUND)
    message(STATUS "Found local SFML ${SFML_VERSION} at ${SFML_DIR}")
else()
    message(STATUS "Local SFML 3 not found. Fetching SFML 3.0.2 via FetchContent...")
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static SFML libraries" FORCE)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.2
        GIT_SHALLOW ON
    )
    FetchContent_MakeAvailable(SFML)
endif()

# 2. Define the HostageRescue executable (Phase 1 entry point)
add_executable(HostageRescue hostagerescue.cpp)
target_compile_features(HostageRescue PRIVATE cxx_std_17)
target_link_libraries(HostageRescue PRIVATE SFML::Graphics SFML::Window SFML::System)

# 3. Copy SFML runtime DLLs next to the executable when linking shared libraries on Windows
if(WIN32)
    get_target_property(_sfml_gfx_type SFML::Graphics TYPE)
    if(_sfml_gfx_type STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET HostageRescue POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:HostageRescue>
                $<TARGET_FILE_DIR:HostageRescue>
            COMMAND_EXPAND_LISTS
            COMMENT "Copying SFML runtime DLLs to output directory"
        )
    endif()
endif()
