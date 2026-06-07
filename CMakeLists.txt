cmake_minimum_required(VERSION 3.19)

project(DuplicatePhotoFinder
    VERSION 1.0.0
    DESCRIPTION "Find and clean duplicate or visually similar photos"
    LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Build settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt's meta-object compiler / resource / ui handling
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Default to a Release build when the user did not pick one
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# MSVC needs /utf-8 so the UTF-8 string literals in the UI compile correctly
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(OpenCV REQUIRED)

message(STATUS "Qt6 version    : ${Qt6_VERSION}")
message(STATUS "OpenCV version : ${OpenCV_VERSION}")

# ---------------------------------------------------------------------------
# Target
# ---------------------------------------------------------------------------
set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/ImageScanner.cpp
    src/ImageScanner.h
    src/DuplicateDetector.cpp
    src/DuplicateDetector.h
    src/ImageHash.cpp
    src/ImageHash.h
    src/FileUtils.cpp
    src/FileUtils.h
    resources/app.qrc
)

# Embed the Windows application icon + version info (compiled from a .rc file)
if(WIN32)
    list(APPEND PROJECT_SOURCES resources/app.rc)
endif()

# WIN32 -> GUI subsystem application (no console window pops up on Windows)
qt_add_executable(DuplicatePhotoFinder WIN32 ${PROJECT_SOURCES})

target_include_directories(DuplicatePhotoFinder PRIVATE ${OpenCV_INCLUDE_DIRS})

target_link_libraries(DuplicatePhotoFinder PRIVATE
    Qt6::Widgets
    ${OpenCV_LIBS}
)

# ---------------------------------------------------------------------------
# Windows: deploy the Qt runtime next to the executable (best effort).
# This copies the required Qt DLLs and platform plugins so the app can be run
# by double-clicking, without setting up PATH manually.
# ---------------------------------------------------------------------------
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET DuplicatePhotoFinder POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                    --no-translations --no-compiler-runtime
                    "$<TARGET_FILE:DuplicatePhotoFinder>"
            COMMENT "Deploying Qt runtime with windeployqt")
    endif()
endif()
