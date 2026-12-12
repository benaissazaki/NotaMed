qt_add_library(cabinet_appmodule STATIC)

qt_add_qml_module(cabinet_appmodule
    URI Cabinet.App
    VERSION 1.0
    QML_FILES
        Main.qml
        StartupError.qml
        pages/AppShell.qml
        pages/ConsultationEditor.qml
        pages/ConsultationLine.qml
        pages/HomePage.qml
        pages/LicenseSection.qml
        pages/MedicationField.qml
        pages/MedicationDialog.qml
        pages/MedicationsPage.qml
        pages/OnboardingPage.qml
        pages/PatientConsultations.qml
        pages/PatientDetail.qml
        pages/PatientFile.qml
        pages/PatientsPage.qml
        pages/PrescriptionDialog.qml
        pages/SettingsPage.qml
        pages/SettingsBackupsTab.qml
        pages/SettingsPrescriptionsTab.qml
        pages/Sidebar.qml
        pages/WelcomePage.qml
    SOURCES
        AppServices.h
        AppServices.cpp
        LogFile.h
        LogFile.cpp
        SingleInstance.h
        SingleInstance.cpp
        controllers/BackupManager.h
        controllers/BackupManager.cpp
        controllers/BackupSettings.h
        controllers/BackupSettings.cpp
        controllers/FormDates.h
        controllers/LanguageManager.h
        controllers/LanguageManager.cpp
        controllers/LicenseManager.h
        controllers/LicenseManager.cpp
        controllers/PreviewFiles.h
        controllers/PatientFormController.h
        controllers/PatientFormController.cpp
        models/PatientListModel.h
        models/PatientListModel.cpp
        controllers/MedicationFormController.h
        controllers/MedicationFormController.cpp
        models/MedicationListModel.h
        models/MedicationListModel.cpp
        controllers/ConsultationFormController.h
        controllers/ConsultationFormController.cpp
        controllers/PracticeController.h
        controllers/PracticeController.cpp
        controllers/PrescriptionPrinter.h
        controllers/PrescriptionPrinter.cpp
        models/ConsultationLinesModel.h
        models/ConsultationLinesModel.cpp
        models/ConsultationListModel.h
        models/ConsultationListModel.cpp
        models/RecentConsultationsModel.h
        models/RecentConsultationsModel.cpp
)

# Headers are included by file name from generated QML type registration code.
target_include_directories(cabinet_appmodule PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/controllers"
    "${CMAKE_CURRENT_SOURCE_DIR}/models"
)

target_link_libraries(cabinet_appmodule
    PUBLIC
        Qt6::Quick
        Qt6::QuickControls2
        cabinet_core
        cabinet_data
        cabinet_print
        Qt6::PrintSupport
        Qt6::Network
    PRIVATE
        cabinet_theme
        cabinet_style
        cabinet_components
)
cabinet_enable_warnings(cabinet_appmodule)
