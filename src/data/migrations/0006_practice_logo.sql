-- The practice's logo, printed at the top right of prescriptions: a file of the images
-- store (data::FileStore), '' for none.
ALTER TABLE practice ADD COLUMN logo_file TEXT NOT NULL DEFAULT '';
