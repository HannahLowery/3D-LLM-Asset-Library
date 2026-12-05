cmake_minimum_required(VERSION 3.16)

project(QT VERSION 0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 OpenGL Network)

qt_standard_project_setup(REQUIRES 6.8)

# The OpenGL engine (camera, models, shaders...) lives in ../AssetLibrary
set(ASSET_ENGINE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../AssetLibrary)
add_subdirectory(${ASSET_ENGINE_DIR} ${CMAKE_CURRENT_BINARY_DIR}/AssetEngine)

qt_add_executable(appQT
    main.cpp
)

# Shared colors, used as AppTheme.<name> in every QML file
set_source_files_properties(AppTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appQT
    URI QT
    VERSION 1.0
    QML_FILES
        Main.qml
        AppTheme.qml
        Icon.qml
        TitleBar.qml
        ToolStrip.qml
        ClosetPanel.qml
        ChatPanel.qml
        AnnotationLayer.qml
        UploadModelDialog.qml
        SettingsWindow.qml
        EditAssetDialog.qml
        ExportDialog.qml
    SOURCES
        src/ViewportItem.h src/ViewportItem.cpp
        src/SceneRenderer.h src/SceneRenderer.cpp
        src/AssetStore.h src/AssetStore.cpp
        src/WindowControls.h src/WindowControls.cpp
        src/BackendClient.h src/BackendClient.cpp
        src/ModelExporter.h src/ModelExporter.cpp
        src/BlenderLink.h src/BlenderLink.cpp
)

# Shaders are built into the app (read from :/shaders/...)
qt_add_resources(appQT "shaders"
    PREFIX "/shaders"
    BASE ${ASSET_ENGINE_SHADER_DIR}
    FILES
        ${ASSET_ENGINE_SHADER_DIR}/default.vert
        ${ASSET_ENGINE_SHADER_DIR}/default.frag
        ${ASSET_ENGINE_SHADER_DIR}/light.vert
        ${ASSET_ENGINE_SHADER_DIR}/light.frag
)

if(APPLE)
    # Hides the menu bar and Dock for full screen
    enable_language(OBJCXX)
    target_sources(appQT PRIVATE src/MacPresentation.h src/MacPresentation.mm)
    target_link_libraries(appQT PRIVATE "-framework AppKit")
endif()

target_include_directories(appQT PRIVATE src)
# The FastAPI backend the app starts (AssetLibrary/Backend_py, with its .venv)
get_filename_component(ASSETLIB_BACKEND_DIR "${ASSET_ENGINE_DIR}/Backend_py" REALPATH)
target_compile_definitions(appQT PRIVATE ASSETLIB_BACKEND_DIR="${ASSETLIB_BACKEND_DIR}")
# Apple marks OpenGL as deprecated; it still works
target_compile_definitions(appQT PRIVATE GL_SILENCE_DEPRECATION)

set_target_properties(appQT PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appQT
    PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::OpenGL Qt6::Network AssetEngine
)

include(GNUInstallDirs)
install(TARGETS appQT
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
