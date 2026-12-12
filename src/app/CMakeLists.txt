qt_add_executable(cabinet WIN32 MACOSX_BUNDLE
    main.cpp
)

# Window and taskbar icons, drawn by tools/logo/make_logo.py.
set(cabinet_icons "${PROJECT_SOURCE_DIR}/resources/icons")
qt_add_resources(cabinet "app_icons"
    PREFIX "/icons"
    BASE "${cabinet_icons}"
    FILES
        "${cabinet_icons}/app-16.png"
        "${cabinet_icons}/app-24.png"
        "${cabinet_icons}/app-32.png"
        "${cabinet_icons}/app-48.png"
        "${cabinet_icons}/app-64.png"
        "${cabinet_icons}/app-128.png"
        "${cabinet_icons}/app-256.png"
        "${cabinet_icons}/app-512.png"
)

target_compile_definitions(cabinet PRIVATE CABINET_VERSION="${PROJECT_VERSION}")

# Licensing: the public key that checks licence keys (tools/license keygen writes it).
set(cabinet_license_key "")
if(CABINET_ENABLE_LICENSING)
    set(cabinet_key_file "${PROJECT_SOURCE_DIR}/packaging/license-public.key")
    if(NOT EXISTS "${cabinet_key_file}")
        message(FATAL_ERROR "CABINET_ENABLE_LICENSING is on but ${cabinet_key_file} is missing: "
                            "build the cabinet-license tool and run `cabinet-license keygen`.")
    endif()
    file(STRINGS "${cabinet_key_file}" cabinet_license_key LIMIT_COUNT 1)
    string(STRIP "${cabinet_license_key}" cabinet_license_key)
    if(NOT cabinet_license_key MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "${cabinet_key_file} must hold the public key in hex")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${cabinet_key_file}")
endif()
target_compile_definitions(cabinet PRIVATE CABINET_LICENSE_PUBLIC_KEY="${cabinet_license_key}")

target_link_libraries(cabinet PRIVATE
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    cabinet_data
    cabinet_appmodule
    cabinet_themeplugin
    cabinet_styleplugin
    cabinet_componentsplugin
    cabinet_appmoduleplugin
)
cabinet_enable_warnings(cabinet)

# Windows: icon and version in the executable.
if(WIN32)
    set(CABINET_ICO "${PROJECT_SOURCE_DIR}/resources/icons/app.ico")
    configure_file("${PROJECT_SOURCE_DIR}/packaging/windows/app.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/app.rc" @ONLY)
    target_sources(cabinet PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
endif()

# Windows: the executable with the Qt and compiler libraries it needs, as a folder that runs
# without installing anything. Only the "app" component: SQLite would add its headers.
if(WIN32)
    install(TARGETS cabinet RUNTIME DESTINATION bin COMPONENT app)
    # Where the QML files are: Qt copies the modules they import.
    set_target_properties(cabinet PROPERTIES
        QT_QML_IMPORT_SCANNER_EXTRA_ROOT_PATHS "${PROJECT_SOURCE_DIR}/src/Cabinet")
    qt_generate_deploy_qml_app_script(TARGET cabinet OUTPUT_SCRIPT cabinet_deploy_script
                                      NO_COMPILER_RUNTIME)
    install(SCRIPT "${cabinet_deploy_script}" COMPONENT app)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT app)
    include(InstallRequiredSystemLibraries)
endif()

# Linux: the executable, its .desktop entry and icons, so desktops find the icon.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS cabinet RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/cabinet.desktop"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(size 16 24 32 48 64 128 256 512)
        install(FILES "${PROJECT_SOURCE_DIR}/resources/icons/app-${size}.png"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME cabinet.png)
    endforeach()
endif()
