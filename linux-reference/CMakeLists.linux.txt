cmake_minimum_required(VERSION 3.21)
project(lamer-ai VERSION 0.12 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# The Plasma companion uses Qt Quick/QML for its native applet and Qt D-Bus
# for a single shared assistant backend. These are required for this release.
find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Widgets Network DBus Qml Quick)
# QTP0001 makes the default QML resource prefix explicit and avoids the
# developer warning emitted by Qt 6.5+ for qt_add_qml_module().
if(QT_KNOWN_POLICY_QTP0001)
    qt_policy(SET QTP0001 NEW)
endif()
find_package(KF6 COMPONENTS GlobalAccel QUIET)

qt_add_executable(lamer-ai
    src/main.cpp
    src/assistantpopup.cpp
    src/assistantpopup.h
    src/assistantdbus.cpp
    src/assistantdbus.h
    src/plugins/kjvscannerplugin.cpp
    src/plugins/kjvscannerplugin.h
    src/plugins/willstoryplugin.cpp
    src/plugins/willstoryplugin.h
    src/plugins/resumebuilderplugin.cpp
    src/plugins/resumebuilderplugin.h
    src/plugins/aitoolsmanager.cpp
    src/plugins/aitoolsmanager.h
    resources/resources.qrc
)

target_link_libraries(lamer-ai PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::DBus
)

target_compile_definitions(lamer-ai PRIVATE
    LAMER_AI_VERSION="${PROJECT_VERSION}"
    LAMER_AI_HAVE_QTDBUS=1
)

target_compile_options(lamer-ai PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

if(TARGET KF6::GlobalAccel)
    target_link_libraries(lamer-ai PRIVATE KF6::GlobalAccel)
    target_compile_definitions(lamer-ai PRIVATE LAMER_AI_HAVE_KGLOBALACCEL=1)
endif()

include(GNUInstallDirs)
set(LAMER_AI_EXECUTABLE "${CMAKE_INSTALL_FULL_BINDIR}/lamer-ai")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/lamer-ai.desktop.in"
    "${CMAKE_CURRENT_BINARY_DIR}/lamer-ai.desktop"
    @ONLY
)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/packaging/dbus/org.lamersparky.LamerAI.service.in"
    "${CMAKE_CURRENT_BINARY_DIR}/org.lamersparky.LamerAI.service"
    @ONLY
)

install(TARGETS lamer-ai RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/lamer-ai")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/lamer-ai.desktop"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES resources/brain-circuit.svg
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
    RENAME lamer-ai.svg)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/org.lamersparky.LamerAI.service"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/dbus-1/services")

# Build a small Qt Quick QML module that exposes the session-bus client to the
# pure-QML Plasma applet. Keep its plugin next to the generated qmldir.
set(PLASMOID_PACKAGE_DIR "${CMAKE_CURRENT_BINARY_DIR}/plasmoid/package")
set(PLASMOID_QML_MODULE_DIR "${PLASMOID_PACKAGE_DIR}/contents/ui/org/lamersparky/lamerbridge")
file(MAKE_DIRECTORY
    "${PLASMOID_PACKAGE_DIR}/contents/ui"
    "${PLASMOID_PACKAGE_DIR}/contents/images"
    "${PLASMOID_PACKAGE_DIR}/contents/images/ui-sprites"
)
configure_file(src/plasmoid/metadata.json "${PLASMOID_PACKAGE_DIR}/metadata.json" COPYONLY)
configure_file(src/plasmoid/main.qml "${PLASMOID_PACKAGE_DIR}/contents/ui/main.qml" COPYONLY)
configure_file(resources/lamer-team.jpg "${PLASMOID_PACKAGE_DIR}/contents/images/lamer-team.jpg" COPYONLY)
configure_file(resources/lamer-observatory.jpg "${PLASMOID_PACKAGE_DIR}/contents/images/lamer-observatory.jpg" COPYONLY)
configure_file(resources/brain-circuit-red.svg "${PLASMOID_PACKAGE_DIR}/contents/images/brain-circuit-red.svg" COPYONLY)
configure_file(resources/icon-eject.svg "${PLASMOID_PACKAGE_DIR}/contents/images/icon-eject.svg" COPYONLY)
set(LAMER_AI_UI_SPRITES
    brand-logo.png logo.png studio.png icon-down-arrow.png icon-up-arrow.png icon-power.png icon-folder.png
    button-save.png button-clear.png button-send.png button-cancel.png
    button-apply.png button-ok.png button-close.png button-pause.png button-resume.png
    button-stop.png button-back.png button-next.png button-up.png button-down.png
    button-minimize.png button-maximize.png
)
foreach(sprite IN LISTS LAMER_AI_UI_SPRITES)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/ui-sprites/${sprite}"
        "${PLASMOID_PACKAGE_DIR}/contents/images/ui-sprites/${sprite}"
        COPYONLY
    )
endforeach()

qt_add_qml_module(lamerbridge
    URI org.lamersparky.lamerbridge
    VERSION 1.0
    SHARED
    PLUGIN_TARGET lamerbridgeplugin
    NO_PLUGIN_OPTIONAL
    OUTPUT_DIRECTORY "${PLASMOID_QML_MODULE_DIR}"
    SOURCES
        src/plasmoid/lamerbridge.cpp
        src/plasmoid/lamerbridge.h
)
# Qt's generated qmltyperegistrations.cpp includes the headers containing
# QML_ELEMENT declarations. Keep the declaration header on the target include
# path so the generated registration unit can resolve LamerBridge.
target_include_directories(lamerbridge PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/plasmoid"
)
target_link_libraries(lamerbridge PRIVATE Qt6::Core Qt6::DBus Qt6::Qml Qt6::Quick)
set_target_properties(lamerbridge PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    LIBRARY_OUTPUT_DIRECTORY "${PLASMOID_QML_MODULE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${PLASMOID_QML_MODULE_DIR}"
)
# The applet package is installed by kpackagetool6 (which copies the staged
# files, rather than running CMake's target install step). Use $ORIGIN in the
# build artifacts themselves so the QML plugin can find liblamerbridge.so both
# in the build package and after KPackage copies the pair into Plasma's folder.
set_target_properties(lamerbridge lamerbridgeplugin PROPERTIES
    BUILD_WITH_INSTALL_RPATH TRUE
    INSTALL_RPATH "$ORIGIN"
)

# Keep the entire applet as one self-contained KPackage under the build tree.
# install.sh hands this directory to kpackagetool6, which validates and registers
# it as a Plasma/Applet package. Do not scatter-install individual files: that
# bypasses KPackage's package index and can leave an applet invisible to Add Widgets.
add_custom_target(plasmoid-package DEPENDS lamerbridgeplugin)
set(PLASMOID_ID "com.lamersparky.lamerai")
