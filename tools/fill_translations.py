#!/usr/bin/env python3
"""Fills a Qt Linguist .ts file from a JSON map of source text to translation.

    tools/fill_translations.py translations/app_fr.ts fr.json [--context Sidebar]

The JSON maps each source text to its translation, or for plural messages (%n) to the
list of plural forms (English 2, French 2, Arabic 6: zero, one, two, few, many, other).
Entries the code no longer uses ("vanished") are dropped; untranslated entries without a
mapping are listed and left untranslated. Run the <Project>_lupdate target afterwards to
normalize the file, and rebuild: the compiled translations are embedded.
"""
import argparse
import json
import sys
import xml.etree.ElementTree as ET


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("ts")
    parser.add_argument("translations", help="JSON file: source text -> translation(s)")
    parser.add_argument("--context", help="only messages of this context (QML file or class)")
    args = parser.parse_args()

    with open(args.translations, encoding="utf-8") as f:
        mapping = json.load(f)
    tree = ET.parse(args.ts)
    missing = []
    filled = 0
    for context in tree.getroot().findall("context"):
        name = context.findtext("name")
        if args.context and name != args.context:
            continue
        for message in list(context.findall("message")):
            translation = message.find("translation")
            kind = translation.get("type")
            if kind in ("vanished", "obsolete"):
                context.remove(message)
                continue
            if kind != "unfinished":
                continue
            source = message.findtext("source")
            if source not in mapping:
                missing.append(f"{name}: {source}")
                continue
            value = mapping[source]
            if message.get("numerus") == "yes":
                for form in list(translation):
                    translation.remove(form)
                translation.text = None
                for form in (value if isinstance(value, list) else [value]):
                    ET.SubElement(translation, "numerusform").text = form
            else:
                translation.text = value
            del translation.attrib["type"]
            filled += 1
    tree.write(args.ts, encoding="utf-8", xml_declaration=True)
    print(f"{args.ts}: {filled} filled, {len(missing)} missing")
    for line in missing:
        print("  missing:", line)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
