CREATE TABLE medication (
    id          TEXT PRIMARY KEY NOT NULL, -- UUIDv7
    name        TEXT NOT NULL CHECK (name <> ''),
    -- The name in search form: unique, so "Doliprane" and "doliprane" cannot both exist.
    -- Also the sort order of the list.
    search_text TEXT NOT NULL UNIQUE CHECK (search_text <> ''),
    created_at  TEXT NOT NULL CHECK (created_at IS strftime('%Y-%m-%dT%H:%M:%fZ', created_at)),
    updated_at  TEXT NOT NULL CHECK (updated_at IS strftime('%Y-%m-%dT%H:%M:%fZ', updated_at))
) STRICT;
