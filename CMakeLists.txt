
cmake_minimum_required(VERSION 3.25)

project(ImageViewer
    VERSION 1.0.0
    DESCRIPTION "A lightweight cross-platform image viewer"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Find wxWidgets
set(wxWidgets_USE_STATIC ON)

find_package(wxWidgets 3.2 CONFIG REQUIRED COMPONENTS core base)

# Application sources
add_executable(ImageViewer
    src/main.cpp
)

# Windows-specific resources
if(WIN32)
    target_sources(ImageViewer PRIVATE
        resources/app.rc
    )

    set_target_properties(ImageViewer PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Link wxWidgets
target_link_libraries(ImageViewer PRIVATE
    wx::wxcore
    wx::wxbase
)
