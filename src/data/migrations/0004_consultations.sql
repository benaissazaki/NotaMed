CREATE TABLE consultation (
    id         TEXT PRIMARY KEY NOT NULL, -- UUIDv7
    -- Deleting a patient deletes their consultations.
    patient_id TEXT NOT NULL REFERENCES patient (id) ON DELETE CASCADE,
    date       TEXT NOT NULL CHECK (date IS date(date)),
    symptoms   TEXT NOT NULL DEFAULT '',
    diseases   TEXT NOT NULL DEFAULT '',
    created_at TEXT NOT NULL CHECK (created_at IS strftime('%Y-%m-%dT%H:%M:%fZ', created_at)),
    updated_at TEXT NOT NULL CHECK (updated_at IS strftime('%Y-%m-%dT%H:%M:%fZ', updated_at))
) STRICT;

-- A patient's consultations, newest first.
CREATE INDEX consultation_patient_date ON consultation (patient_id, date);

-- The medications given at a consultation, in the order they were written.
CREATE TABLE consultation_medication (
    consultation_id TEXT NOT NULL REFERENCES consultation (id) ON DELETE CASCADE,
    position        INTEGER NOT NULL CHECK (position >= 0),
    -- A medication given at a consultation cannot be deleted.
    medication_id   TEXT NOT NULL REFERENCES medication (id) ON DELETE RESTRICT,
    quantity        TEXT NOT NULL DEFAULT '',
    PRIMARY KEY (consultation_id, position)
) STRICT, WITHOUT ROWID;

CREATE INDEX consultation_medication_medication ON consultation_medication (medication_id);
