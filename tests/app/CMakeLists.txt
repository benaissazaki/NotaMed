set(notamed_qml_plugins notamed_themeplugin notamed_styleplugin notamed_componentsplugin notamed_appmoduleplugin)

# Loads the real UI offscreen. Set NOTAMED_SCREENSHOT_DIR to save screenshots of each screen.
notamed_add_test(tst_app
    SOURCES tst_app.cpp TestEnvironment.h
    LIBS notamed_appmodule Qt6::QuickControls2 ${notamed_qml_plugins})

notamed_add_test(tst_patient_form
    SOURCES tst_patient_form.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_medication_form
    SOURCES tst_medication_form.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_consultation_form
    SOURCES tst_consultation_form.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_prescription_printer
    SOURCES tst_prescription_printer.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins} Qt6::Pdf)

notamed_add_test(tst_backup_settings
    SOURCES tst_backup_settings.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_backup_manager
    SOURCES tst_backup_manager.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_encryption_controller
    SOURCES tst_encryption_controller.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins} Qt6::Pdf)

notamed_add_test(tst_recent_consultations
    SOURCES tst_recent_consultations.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_single_instance
    SOURCES tst_single_instance.cpp
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_log_file
    SOURCES tst_log_file.cpp
    LIBS notamed_appmodule ${notamed_qml_plugins})

notamed_add_test(tst_support_report
    SOURCES tst_support_report.cpp TestEnvironment.h
    LIBS notamed_appmodule ${notamed_qml_plugins})
