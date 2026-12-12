qt_add_executable(notamed WIN32 MACOSX_BUNDLE
    main.cpp
)

# Window and taskbar icons, drawn by tools/logo/make_logo.py.
set(notamed_icons "${PROJECT_SOURCE_DIR}/resources/icons")
qt_add_resources(notamed "app_icons"
    PREFIX "/icons"
    BASE "${notamed_icons}"
    FILES
        "${notamed_icons}/app-16.png"
        "${notamed_icons}/app-24.png"
        "${notamed_icons}/app-32.png"
        "${notamed_icons}/app-48.png"
        "${notamed_icons}/app-64.png"
        "${notamed_icons}/app-128.png"
        "${notamed_icons}/app-256.png"
        "${notamed_icons}/app-512.png"
)

target_compile_definitions(notamed PRIVATE NOTAMED_VERSION="${PROJECT_VERSION}")

# Licensing: the public key that checks licence keys (tools/license keygen writes it).
set(notamed_license_key "")
if(NOTAMED_ENABLE_LICENSING)
    set(notamed_key_file "${PROJECT_SOURCE_DIR}/packaging/license-public.key")
    if(NOT EXISTS "${notamed_key_file}")
        message(FATAL_ERROR "NOTAMED_ENABLE_LICENSING is on but ${notamed_key_file} is missing: "
                            "build the notamed-license tool and run `notamed-license keygen`.")
    endif()
    file(STRINGS "${notamed_key_file}" notamed_license_key LIMIT_COUNT 1)
    string(STRIP "${notamed_license_key}" notamed_license_key)
    if(NOT notamed_license_key MATCHES "^[0-9a-f]+$")
        message(FATAL_ERROR "${notamed_key_file} must hold the public key in hex")
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${notamed_key_file}")
endif()
target_compile_definitions(notamed PRIVATE NOTAMED_LICENSE_PUBLIC_KEY="${notamed_license_key}")

target_link_libraries(notamed PRIVATE
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    notamed_data
    notamed_appmodule
    notamed_themeplugin
    notamed_styleplugin
    notamed_componentsplugin
    notamed_appmoduleplugin
)
notamed_enable_warnings(notamed)

# Windows: icon and version in the executable.
if(WIN32)
    set(NOTAMED_ICO "${PROJECT_SOURCE_DIR}/resources/icons/app.ico")
    configure_file("${PROJECT_SOURCE_DIR}/packaging/windows/app.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/app.rc" @ONLY)
    target_sources(notamed PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
endif()

# Windows: the executable with the Qt and compiler libraries it needs, as a folder that runs
# without installing anything. Only the "app" component: SQLite would add its headers.
if(WIN32)
    install(TARGETS notamed RUNTIME DESTINATION bin COMPONENT app)
    # Where the QML files are: Qt copies the modules they import.
    set_target_properties(notamed PROPERTIES
        QT_QML_IMPORT_SCANNER_EXTRA_ROOT_PATHS "${PROJECT_SOURCE_DIR}/src/NotaMed")
    qt_generate_deploy_qml_app_script(TARGET notamed OUTPUT_SCRIPT notamed_deploy_script
                                      NO_COMPILER_RUNTIME
                                      # Reads PDF files as images: not used, and large.
                                      DEPLOY_TOOL_OPTIONS --exclude-plugins qpdf)
    install(SCRIPT "${notamed_deploy_script}" COMPONENT app)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT app)
    include(InstallRequiredSystemLibraries)
    # The legal notices of all this: what is added to it goes in LISEZ-MOI.txt.
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/packaging/licenses/" DESTINATION licenses
            COMPONENT app)
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/resources/fonts" DESTINATION licenses
            COMPONENT app FILES_MATCHING PATTERN "OFL.txt")
    install(FILES "${sqlitecpp_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses/SQLiteCpp
            COMPONENT app)
    install(FILES "${monocypher_SOURCE_DIR}/LICENCE.md" DESTINATION licenses/Monocypher
            COMPONENT app)
endif()

# Linux: the executable, its .desktop entry and icons, so desktops find the icon.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS notamed RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES "${PROJECT_SOURCE_DIR}/packaging/linux/notamed.desktop"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(size 16 24 32 48 64 128 256 512)
        install(FILES "${PROJECT_SOURCE_DIR}/resources/icons/app-${size}.png"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME notamed.png)
    endforeach()
endif()
