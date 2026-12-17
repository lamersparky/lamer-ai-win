cmake_minimum_required(VERSION 3.24)
project(LAMER_AI VERSION 0.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This CMake configuration is for the native Windows fork only.")
endif()

# Compile the native Windows executable icon resource.
enable_language(RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Widgets Network Qml Quick Multimedia)

# The original Linux implementation is deliberately retained in this fork as
# the behavioral/UI baseline. POSIX-dependent code is being migrated behind
# windows/platform; the Windows target is not release-ready until that work is
# integrated and passes the Windows CI + clean-VM acceptance suite.
add_executable(lamer-ai
    src/main.cpp
    src/assistantpopup.cpp
    src/assistantpopup.h
    src/plugins/kjvscannerplugin.cpp
    src/plugins/kjvscannerplugin.h
    src/plugins/willstoryplugin.cpp
    src/plugins/willstoryplugin.h
    src/plugins/resumebuilderplugin.cpp
    src/plugins/resumebuilderplugin.h
    src/plugins/aitoolsmanager.cpp
    src/plugins/aitoolsmanager.h
    resources/resources.qrc
    resources/lamer-ai-win.rc
    windows/platform/windowsplatform.cpp
    windows/platform/windowsplatform.h
    windows/ipc/ipcserver.cpp
    windows/ipc/ipcserver.h
    windows/companion/companion.qrc
)

target_include_directories(lamer-ai PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources")

target_link_libraries(lamer-ai PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Qml Qt6::Quick Qt6::Multimedia
)
target_compile_definitions(lamer-ai PRIVATE
    LAMER_AI_VERSION="0.0"
    LAMER_AI_WINDOWS_FORK=1
)
target_compile_options(lamer-ai PRIVATE /W4 /permissive- /Zc:__cplusplus)

set_target_properties(lamer-ai PROPERTIES
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "LAMER-AI"
)

include(GNUInstallDirs)
install(TARGETS lamer-ai RUNTIME DESTINATION .)
install(FILES LICENSE README-WINDOWS.md DESTINATION .)
