# Persistence: the only layer that knows SQL.
qt_add_library(notamed_data STATIC
    Database.h
    Database.cpp
    Encryption.h
    Encryption.cpp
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

# Migrations are embedded under :/notamed/migrations.
# Migration files are append-only: never edit one after it has been committed.
qt_add_resources(notamed_data "migrations"
    PREFIX "/notamed"
    FILES
        migrations/0001_initial.sql
        migrations/0002_patients.sql
        migrations/0003_medications.sql
        migrations/0004_consultations.sql
        migrations/0005_practice.sql
        migrations/0006_practice_logo.sql
        migrations/0007_official_medications.sql
        migrations/0008_consultation_duration.sql
        migrations/0009_practice_order_number.sql
        migrations/0010_practice_print_date_title.sql
        migrations/0011_practice_footer_space.sql
        migrations/0012_practice_text_color.sql
)

target_include_directories(notamed_data PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(notamed_data PUBLIC notamed_core Qt6::Core SQLiteCpp)
target_link_libraries(notamed_data PRIVATE monocypher SQLite::SQLite3)
notamed_enable_warnings(notamed_data)
