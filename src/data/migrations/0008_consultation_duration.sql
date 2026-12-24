-- How long to take a medication, free text: "5 jours", "1 mois".
ALTER TABLE consultation_medication ADD COLUMN duration TEXT NOT NULL DEFAULT '';
