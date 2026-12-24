-- The doctor's registration number with the medical council ("N° d'Ordre"), free text,
-- printed in the letterhead when filled.
ALTER TABLE practice ADD COLUMN order_number TEXT NOT NULL DEFAULT '';
