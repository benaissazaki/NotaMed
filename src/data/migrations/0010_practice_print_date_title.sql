-- Whether prescriptions print the date and their "Ordonnance" title.
ALTER TABLE practice ADD COLUMN print_date INTEGER NOT NULL DEFAULT 1
    CHECK (print_date IN (0, 1));
ALTER TABLE practice ADD COLUMN print_title INTEGER NOT NULL DEFAULT 1
    CHECK (print_title IN (0, 1));
