#!/usr/bin/env python3
"""Makes the migration that adds Algeria's official medicines to the list of medications.

    tools/medications_migration.py NOMENCLATURE.xlsx src/data/migrations/0007_x.sql

The Excel file is the "nomenclature nationale des produits pharmaceutiques" of the ministry:
https://www.miph.gov.dz/fr/nomenclature-nationale-des-produits-pharmaceutiques
Only its first sheet is read: the others hold the medicines withdrawn or not renewed. For a
newer file, make a new migration: one that was released must never change. Needs openpyxl.
"""
import hashlib
import re
import sys
import unicodedata
import uuid
from decimal import Decimal

import openpyxl

BRAND, FORM, DOSAGE = "NOM DE MARQUE", "FORME", "DOSAGE"

# The abbreviations and misspellings of the forms. The others stay as the file has them.
FORM_WORDS = {
    "AD": "ADULTE", "AERO": "AEROSOL", "APP": "APPLICATION", "APPL": "APPLICATION",
    "APPLI": "APPLICATION", "APPLIC": "APPLICATION", "AURC": "AURICULAIRE",
    "AURIC": "AURICULAIRE", "BUCC": "BUCCALE", "BUV": "BUVABLE", "BUVABE": "BUVABLE",
    "BUVALE": "BUVABLE", "COLLY": "COLLYRE", "COMP": "COMPRIME", "COMPRIMPE": "COMPRIME",
    "COMRIME": "COMPRIME", "COMRPIME": "COMPRIME", "COPRIME": "COMPRIME",
    "DERM": "DERMIQUE", "DIL": "DILUER", "DILIER": "DILUER", "DISPERS": "DISPERSIBLE",
    "DRG": "DRAGEE", "DS": "DANS", "EFFERVESSANT": "EFFERVESCENT", "ENRO": "ENROBE",
    "FL": "FLACON", "GASTRORESIST": "GASTRO-RESISTANT", "GELLULE": "GELULE",
    "GLES": "GELULE", "GOUTES": "GOUTTES", "GOUTTESL": "GOUTTES", "GTTES": "GOUTTES",
    "INST": "INSTILLATION", "INTRAVEINEUE": "INTRAVEINEUSE", "LIB": "LIBERATION",
    "LIQUID": "LIQUIDE", "LYPHILISEE": "LYOPHILISEE", "LYOPHIULISAT": "LYOPHILISAT",
    "MICRGLES": "MICROGRANULES", "NAS": "NASALE", "NEB": "POUR NEBULISATION",
    "OPHT": "OPHTALMIQUE", "OR": "ORALE", "P": "POUR", "PARENT": "PARENTERAL",
    "PDRE": "POUDRE", "PERFEUSION": "PERFUSION", "POIUR": "POUR", "POR": "POUR",
    "POUDRECPOUR": "POUDRE POUR", "PR": "POUR", "PREREMLIE": "PREREMPLIE", "PRO": "PROLONGEE",
    "PROL": "PROLONGEE", "PROLONGE": "PROLONGEE", "REC": "RECTALE", "RECT": "RECTALE",
    "SEC": "SECABLE", "SERING": "SERINGUE", "SIOLUTION": "SOLUTION", "SO": "SOLUTION",
    "SOL": "SOLUTION", "SOLOTION": "SOLUTION", "SOLU": "SOLUTION", "SOLUT": "SOLUTION",
    "SOLV": "SOLVANT", "SOLVT": "SOLVANT", "SPYAY": "SPRAY", "SUS": "SUSPENSION",
    "SUSP": "SUSPENSION", "SUSPENSSION": "SUSPENSION",
}
# Said with "pour", unless one of these comes before.
PURPOSES = {"INHA": "INHALATION", "INHAL": "INHALATION", "PERF": "PERFUSION", "PER": "PERFUSION",
            "PUL": "PULVERISATION", "PULV": "PULVERISATION"}
JOINING = {"POUR", "EN", "OU", "ET", "PAR"}
INJECTABLE = {"SOLUTION", "SUSPENSION", "EMULSION", "PREPARATION", "ET"}
ACCENTS = {word.translate(str.maketrans("éèâï", "eeai")): word for word in (
    "aérosol âgé comprimé comprimés concentré concentrée crème cutané cutanée dragée émulsion"
    " enrobé entérale gélule gélules gradué graduée hémodialyse hémofiltration imprégnée intrathécale"
    " lésionnelle libération lidocaïne lyophilisé lyophilisée médicamenteux médullaire mèche mélange modifiée"
    " nébulisation nébuliseur parentéral pelliculé pelliculés péridurale péritonéale"
    " préparation prérempli préremplie prolongée pulvérisation récipient réhydratation"
    " résistant résistante résistantes résistants sécable stérile vésicale").split()}
KEPT_UPPER = {"IV", "IM", "SC", "LP", "IP"}
UNITS = {"MG": "mg", "ML": "ml", "G": "g", "L": "l", "KG": "kg", "UG": "µg", "ΜG": "µg",
         "ΜL": "µl", "MMOL": "mmol"}


def full_word(word, before):
    """`word` of a form in full, `before` being the one before it ("" at the start)."""
    if word in PURPOSES:
        return PURPOSES[word] if before in JOINING else "POUR " + PURPOSES[word]
    if word in ("INJ", "INJECT"):
        if before in ("POUR", "EN"):
            return "INJECTION"
        return "INJECTABLE" if before in INJECTABLE else word
    if word in ("LYO", "LYOP", "LYOPH", "LYOPHI"):
        return "LYOPHILISEE" if before == "POUDRE" else "LYOPHILISAT"
    if word == "CONC":
        return "CONCENTREE" if before == "SOLUTION" else "CONCENTRE"
    if word == "AMP":
        return "AMPOULE" if before in ("", "EN") else "EN AMPOULE"
    if word == "PREREMPL":
        return "PREREMPLIE" if before == "SERINGUE" else "PREREMPLI"
    if word == "PREREMPLIE" and before == "STYLO":
        return "PREREMPLI"
    if word == "SOL" and before == "ET":
        return word  # the solution, or the solvent of the powder
    if word == "BUCCAL" and before == "INHALATION":
        return "BUCCALE"
    if word == "NAS" and before == "AEROSOL":
        return "NASAL"
    return FORM_WORDS.get(word, word)


def form_text(text):
    text = text.upper()
    for pattern, full in ((r"\bS ?[/.] ?C\b", "SC"), (r"\bI ?[/.] ?V\b", "IV"),
                          (r"\bI ?[/.] ?M\b", "IM"), (r"\bPRE[ -]?REM?P?LI(E?)\b", r"PREREMPLI\1"),
                          (r"LYOPHILIS2E", "LYOPHILISEE"), (r"STYLO9", "STYLO"),
                          (r"IMSOL", "IM SOL"),
                          (r"\b(P|PR)[ ./]+(?=[A-Z])", "POUR "),
                          (r"\b(SOLU?T?),", r"\1 "),
                          (r"(?<!\d)\.", " ")):  # what ends an abbreviation
        text = re.sub(pattern, full, text)
    result = []
    before = ""
    for word in re.findall(r"[^\W\d_]+|[\W\d_]+", text):
        if word[0].isalpha():
            word = full_word(word, before)
            before = word.split()[-1]
            if word not in KEPT_UPPER:
                word = " ".join(ACCENTS.get(w, w) for w in re.split(" ", word.lower()))
                word = "à" if word == "a" else word.replace("gastro-resistant", "gastro-résistant")
        result.append(word)
    text = re.sub(r" +([,)])", r"\1", " ".join("".join(result).split()))
    return re.sub(r",(?=[^\W\d_])", ", ", text)


def dosage_text(value):
    if value is None:
        return ""
    text = str(value) if isinstance(value, str) else format(Decimal(str(value)), "f")
    text = " ".join(text.replace("*", "").split())
    if not text.strip("-"):
        return ""
    # 2 % is stored as 0,02, whatever the cell shows.
    if re.fullmatch(r"0+[.,]\d+", text):
        percent = format((Decimal(text.replace(",", ".")) * 100).normalize(), "f")
        return percent.replace(".", ",") + " %"
    if re.fullmatch(r"[\d.,]+", text):
        sys.exit(f"A dosage without a unit: {text}")
    # The units after a number or a slash: "10MG/5ML" -> "10 mg/5 ml".
    text = re.sub(r"(?<=[\d/ ])([^\W\d_]+)(?![^\W\d_])",
                  lambda m: UNITS.get(m[1].upper(), m[1]), text)
    text = re.sub(r"(?<=\d)(?=(?:mg|ml|g|l|kg|µg|µl|mmol|UI|MUI|KUI)(?![^\W\d_]))", " ", text)
    return re.sub(r"(?<=\d)%", " %", text)


def brand_text(text):
    def word(match):
        w = match[0]
        if w in ("DE", "DU", "ET", "AU", "EN", "AVEC", "SANS", "POUR"):
            return w.lower() if match.start() else w.capitalize()
        return w.capitalize() if len(w) > 3 or w == "CO" else w

    return re.sub(r"[^\W\d_]+", word, text)


def name_of(brand, dosage, form):
    brand = brand_text(" ".join(str(brand).split()))
    dosage = dosage_text(dosage)
    form = form_text(" ".join(str(form or "").split()).strip("- "))
    # "Glucophage 850" of 850 mg, "Unicaine 1%" of 1 %: the number once.
    number = re.search(r" ([\d.,]+) ?(%?)$", brand)
    if number and re.match(re.escape(number[1]) + r" " + (number[2] or r"[^\W\d_]"), dosage):
        brand = brand[:number.start()]
    return " ".join(part for part in (brand, dosage, form) if part)


def search_text(name):
    """As normalizeForSearch() of the application writes it (a test compares them)."""
    letters = (c for c in unicodedata.normalize("NFD", name) if unicodedata.category(c) != "Mn")
    return " ".join("".join(letters).casefold().split())


def id_of(search):
    """A UUIDv7, always the same for a name, so that a migration can be made again."""
    digest = bytearray(hashlib.sha256(search.encode()).digest()[:16])
    digest[0:6] = (1785542400000).to_bytes(6, "big")  # 2026-08-01
    digest[6] = 0x70 | digest[6] & 0x0F
    digest[8] = 0x80 | digest[8] & 0x3F
    return str(uuid.UUID(bytes=bytes(digest)))


def products(path):
    """(brand, dosage, form) of each product, as the Excel file has them."""
    columns = None
    for row in openpyxl.load_workbook(path, read_only=True).worksheets[0].values:
        if columns is None:
            titles = [str(cell).strip() for cell in row]
            if BRAND in titles:
                columns = [titles.index(title) for title in (BRAND, DOSAGE, FORM)]
        elif len(row) > max(columns) and row[columns[0]]:
            yield tuple(row[column] for column in columns)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    names = {}
    for product in products(sys.argv[1]):
        name = name_of(*product)
        names.setdefault(search_text(name), name)

    def quoted(text):
        return "'" + text.replace("'", "''") + "'"

    rows = ",\n".join(f"({quoted(id_of(search))}, {quoted(name)}, {quoted(search)})"
                      for search, name in sorted(names.items()))
    with open(sys.argv[2], "w", encoding="utf-8") as f:
        f.write(f"""\
-- The medicines registered in Algeria, made by tools/medications_migration.py. One that the
-- doctor has already is left as it is: the same name, or the same id if they renamed it.
WITH official (id, name, search_text) AS (VALUES
{rows}
)
INSERT INTO medication (id, name, search_text, created_at, updated_at)
SELECT id, name, search_text, '2026-08-01T00:00:00.000Z', '2026-08-01T00:00:00.000Z'
FROM official WHERE true
ON CONFLICT DO NOTHING;
""")
    print(f"{len(names)} medicines")


if __name__ == "__main__":
    main()
