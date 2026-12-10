CREATE TABLE patient (
    id             TEXT PRIMARY KEY NOT NULL, -- UUIDv7
    last_name      TEXT NOT NULL CHECK (last_name <> ''),
    first_name     TEXT NOT NULL CHECK (first_name <> ''),
    birth_date     TEXT CHECK (birth_date IS date(birth_date)),
    address        TEXT NOT NULL DEFAULT '',
    phone          TEXT NOT NULL DEFAULT '',
    insertion_date TEXT NOT NULL CHECK (insertion_date IS date(insertion_date)),
    search_text    TEXT NOT NULL DEFAULT '',
    created_at     TEXT NOT NULL CHECK (created_at IS strftime('%Y-%m-%dT%H:%M:%fZ', created_at)),
    updated_at     TEXT NOT NULL CHECK (updated_at IS strftime('%Y-%m-%dT%H:%M:%fZ', updated_at))
) STRICT;

-- The list is sorted by search_text (last name, then first name).
CREATE INDEX patient_search_text ON patient (search_text);
