cmake_minimum_required(VERSION 3.15)
project(FileOwnershipDetectorPersonal VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Windows-specific settings
if(WIN32)
    add_definitions(-DWINDOWS_VERSION)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Set output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Create directories
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/scripts)

# Find and move source files to src/ directory (one-time setup)
# You'll need to manually move files or run this as a script once

# Source files (update paths after moving files)
set(SOURCES
    src/main.cpp
    src/OSLevelChangeDetector.cpp
    src/WindowsFileOwnershipDetector.cpp
    src/ProcessFileMonitor.cpp
    src/FastGitStatusReader.cpp
    src/PersonalChangeFilter.cpp
    src/VPNUtils.cpp
)

# Header files (update paths after moving files)
set(HEADERS
    include/OSLevelChangeDetector.h
    include/WindowsFileOwnershipDetector.h
    include/ProcessFileMonitor.h
    include/FastGitStatusReader.h
    include/PersonalChangeFilter.h
    include/VPNUtils.h
    include/GitChangeTracker.h
    include/FastContentAnalyzer.h
    include/LineEndingAnalyzer.h
)

# Main executable
add_executable(FileOwnershipDetectorPersonal ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(FileOwnershipDetectorPersonal PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Windows libraries
if(WIN32)
    target_link_libraries(FileOwnershipDetectorPersonal PRIVATE
        psapi
        advapi32
        kernel32
    )
    
    # Static linking for GCC/MinGW
    if(MINGW)
        target_link_options(FileOwnershipDetectorPersonal PRIVATE
            -static-libgcc
            -static-libstdc++
            -static
        )
    endif()
endif()

# Optimization
target_compile_options(FileOwnershipDetectorPersonal PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/O2 /Oi>
    $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>:-O3>
)

# Set output name and properties
set_target_properties(FileOwnershipDetectorPersonal PROPERTIES
    OUTPUT_NAME "FileOwnershipDetectorPersonal"
    VERSION ${PROJECT_VERSION}
)

# Install target (optional)
install(TARGETS FileOwnershipDetectorPersonal
    RUNTIME DESTINATION bin
)