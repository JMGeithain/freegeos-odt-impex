# Testbericht ODT-Import

Stand: 15.12.2026. Alle Angaben ehrlich: Was hier nicht geprüft
wurde, steht unten als offen.

## Host-Tests (Scanner-Kern)

`tests/hosttest.c` + `tests/run_tests.py`, gebaut mit
`gcc -O2 -o hosttest hosttest.c ../odtscan.c -lz`:
**16/16 OK**.

- `t1.odt` (synthetische ODT-Struktur): Überschrift Ebene 1,
  zentriert, fett 16 pt über Elternstil aus `styles.xml`
  (Heading_20_1) + Automatikstil in `content.xml`;
  kursiv/unterstrichen per Span-Stil; Umlaute als korrekte
  GEOS-Bytes; Entity, `text:tab`, `text:s`, `text:line-break`.
- `t2.odt`: verschachtelte Liste (Ebenen 0/1), Tabelle.
- `t3.odt`: 3.000 Absätze stromweise vollständig gelesen.
- `t4.docx`: DOCX als Negativtest sauber abgelehnt
  (kein ODT-`mimetype`).
- `t5.odt`: kein ZIP → abgelehnt. `t6.odt`: abgeschnittenes
  ZIP → kein Absturz.
- `t7-lo.odt`: **echtes, von LibreOffice geschriebenes ODT**
  (Überschrift, Fett/Kursiv/Unterstrichen, Umlaute/ß,
  Aufzählungs- und nummerierte Liste inkl. Unterpunkt, Tabelle,
  zentriert/rechtsbündig, Link). Dabei gefunden: LibreOffice
  schreibt HTML-Überschriften als `text:p` mit Heading-Stil statt
  `text:h` – Scanner erkennt Überschriften jetzt auch über
  Stilname/Elternkette.

## Build

Library im FreeGEOS-Baum (`Library/Breadbox/Impex/ODT`) mit der
vorhandenen Werkzeugkette gebaut, EXIT=0 im ersten Lauf:
`odt.lib` 8.322 Byte, SHA256
`c2cd0cb47a62d7fe7ee5a5bf230ab1882c10c6367c1540c8f0da03ea5bee4cc4`;
`odtec.lib` 12.062 Byte, SHA256
`78a6ea2a27b232197ac0ea68e391d6b005f5aa7965a00bd18698ae710c693b5f`.
Details in `BUILD.md`.

## GeoWrite-Test (Zielumgebung, DOSBox/Basebox-Konfiguration)

NC-Zielumgebung, `ODT.GEO` in `SYSTEM\IMPEX`, Testdateien in
`DOCUMENT`, Steuerung per xdotool, Screenshot je Schritt:

- Import-Dialog führt „OpenDocument Text (ODT)“ in der
  Formatliste (`shots/09-formats.png`).
- `TEST7.ODT` (LibreOffice-Datei) per Auto-Detect importiert
  (`shots/06-t7-imported.png`): Überschrift „Überschrift aus
  LibreOffice – Grüße aus Geithain“ groß/fett, Fett/Kursiv/
  Unterstrichen, Umlaute äöü ÄÖÜ ß, Listenpunkte, Tabelle
  (Zellen als Absätze), zentriert/rechtsbündig, Linktext.
- Negativtest: DOCX-Datei (`TEST4~1.DOC`) mit ausdrücklich
  gewähltem ODT-Format importiert → saubere Fehlermeldung
  „An error occurred during import. Error Code: TR-04“, kein
  Absturz, Dokument unverändert (`shots/13-neg-docx.png`).

## Offen / nicht verifiziert

- Echtes ODT aus einer anderen Quelle als LibreOffice
  (z. B. Google Docs-Export, OpenOffice) und sehr große
  Dokumente in GeoWrite (hostseitig 3.000 Absätze geprüft).
- Bilder, Fußnoten, Textrahmen (MVP überspringt sie),
  exakte Listen-Nummerierung (nur Aufzählungszeichen/Einzug),
  Tabellen als echte Spalten (Zellen als Absätze mit Tab).
- Token-ID 16482 vor Upstream endgültig bestätigen.
- Export bewusst nicht unterstützt.

## Upload-Empfehlung

Eigenes Repository `freegeos-odt-impex` mit Quellen, Library,
Tests und Screenshots; später ggf. Upstream-PR an
bluewaysw/pcgeos zusammen mit dem DOCX-Translator.
Entscheidung bleibt bei Johannes – bisher kein Upload.
