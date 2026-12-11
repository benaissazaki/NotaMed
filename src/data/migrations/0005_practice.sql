-- The practice's details, for prescriptions: a single row, written on first save.
CREATE TABLE practice (
    id               INTEGER PRIMARY KEY NOT NULL CHECK (id = 1),
    doctor_name      TEXT NOT NULL DEFAULT '',
    specialty        TEXT NOT NULL DEFAULT '',
    address          TEXT NOT NULL DEFAULT '',
    phone            TEXT NOT NULL DEFAULT '',
    preprinted_paper INTEGER NOT NULL DEFAULT 0 CHECK (preprinted_paper IN (0, 1)),
    header_space_mm  INTEGER NOT NULL DEFAULT 45 CHECK (header_space_mm BETWEEN 0 AND 120)
) STRICT;
