set(cabinet_qml_plugins cabinet_themeplugin cabinet_styleplugin cabinet_componentsplugin cabinet_appmoduleplugin)

# Loads the real UI offscreen. Set CABINET_SCREENSHOT_DIR to save screenshots of each screen.
cabinet_add_test(tst_app
    SOURCES tst_app.cpp TestEnvironment.h
    LIBS cabinet_appmodule Qt6::QuickControls2 ${cabinet_qml_plugins})

cabinet_add_test(tst_license_manager
    SOURCES tst_license_manager.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_patient_form
    SOURCES tst_patient_form.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_medication_form
    SOURCES tst_medication_form.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_consultation_form
    SOURCES tst_consultation_form.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_prescription_printer
    SOURCES tst_prescription_printer.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins} Qt6::Pdf)

cabinet_add_test(tst_backup_settings
    SOURCES tst_backup_settings.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_backup_manager
    SOURCES tst_backup_manager.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_recent_consultations
    SOURCES tst_recent_consultations.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_single_instance
    SOURCES tst_single_instance.cpp
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_log_file
    SOURCES tst_log_file.cpp
    LIBS cabinet_appmodule ${cabinet_qml_plugins})

cabinet_add_test(tst_support_report
    SOURCES tst_support_report.cpp TestEnvironment.h
    LIBS cabinet_appmodule ${cabinet_qml_plugins})
