-- The space to leave blank at the bottom of pre-printed paper, as header_space_mm at the top.
ALTER TABLE practice ADD COLUMN footer_space_mm INTEGER NOT NULL DEFAULT 0
    CHECK (footer_space_mm BETWEEN 0 AND 60);
