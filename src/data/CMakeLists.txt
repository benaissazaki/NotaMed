# Persistence: the only layer that knows SQL.
qt_add_library(cabinet_data STATIC
    Database.h
    Database.cpp
    Migrator.h
    Migrator.cpp
    SqlConversions.h
    DataError.h
    FileStore.h
    FileStore.cpp
    Backups.h
    Backups.cpp
    repositories/RepositorySupport.h
    repositories/PatientRepository.h
    repositories/PatientRepository.cpp
    repositories/MedicationRepository.h
    repositories/MedicationRepository.cpp
    repositories/ConsultationRepository.h
    repositories/ConsultationRepository.cpp
    repositories/PracticeRepository.h
    repositories/PracticeRepository.cpp
)

# Migrations are embedded under :/cabinet/migrations.
# Migration files are append-only: never edit one after it has been committed.
qt_add_resources(cabinet_data "migrations"
    PREFIX "/cabinet"
    FILES
        migrations/0001_initial.sql
        migrations/0002_patients.sql
        migrations/0003_medications.sql
        migrations/0004_consultations.sql
        migrations/0005_practice.sql
        migrations/0006_practice_logo.sql
)

target_include_directories(cabinet_data PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(cabinet_data PUBLIC cabinet_core Qt6::Core SQLiteCpp)
cabinet_enable_warnings(cabinet_data)
