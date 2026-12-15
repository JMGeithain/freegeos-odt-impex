# Testbericht ODT-Import

Stand: 15.12.2026. Alle Angaben ehrlich: Was hier nicht geprüft
wurde, steht unten als offen.

## Host-Tests (Scanner-Kern)

`tests/hosttest.c` + `tests/run_tests.py`, gebaut mit
`gcc -O2 -o hosttest hosttest.c ../odtscan.c -lz`:
**38/38 OK** (Stand Bilder/Tabellen/Listen).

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

- `t8.odt`: Listen-Labels (1/2/3, Unterebene a)/b),
  `continue-numbering` → 4., Startwert 5 römisch → v.,
  expliziter Start 9 → ix., Bullet-Zeichen).
- `t9.odt`: Tabelle 2in/3in/1in → Tabstopps 144/360 pt,
  Kopfzeile fett, Zellen per Tab, mehrere Absätze je Zelle
  mit „ / “, leere/verdeckte Zellen.
- `t10.odt`: Bild-Vorscan und Hauptpass in gleicher
  Reihenfolge, externes Bild und Bild in Annotation
  übersprungen, Prozentkodierung im href.
- `t11.odt`: verschachtelte Tabelle abgeflacht, Liste in
  Zelle behält Label.
- `t13-lo.odt`: **LibreOffice-Datei mit PNG- und JPEG-Bild**,
  Tabelle 3 Spalten × Kopfzeile + 3 Zeilen, Aufzählung und
  nummerierte Liste mit Unterpunkten, Umlaute.

## Build

Library im FreeGEOS-Baum (`Library/Breadbox/Impex/ODT`) mit der
vorhandenen Werkzeugkette gebaut (pmake per flock
serialisiert), EXIT=0:
`odt.lib` 17.604 Byte, SHA256
`aaef90e45fa60587fd1a9e169c70236d7ca87940c382a4419647b6798e066f77`;
`odtec.lib` 26.076 Byte, SHA256
`a66e0cc602e8d4509a59a47e169ae5e9e4bcbf3a2603e74e4804bf0112954b96`.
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
- **Bilder/Tabellen/Listen** (eigene ENSEMBLE-Kopie):
  `TEST13.ODT` (`t13-lo.odt`) per Auto-Detect importiert
  (`shots/17-t13-bilder.png`,
  `shots/18-t13-tabelle-listen.png`): PNG (800×400, Anzeige
  239×119 pt) und JPEG (640×320, Anzeige 180×90 pt) sichtbar
  und in Frame-Größe, Tabelle Name/Ort/Bemerkung spaltig mit
  fetter Kopfzeile und Umlauten, Aufzählung mit Unterpunkt,
  nummerierte Liste 1./2./Unterpunkte 1./2./3., Einzug je
  Ebene korrekt.
- `t7-lo.odt` erneut importiert (`shots/19-t7-listen.png`):
  Bullet-Liste mit Unterpunkt und Nummerierung 1./2. mit
  Einzug sichtbar korrekt.

## Offen / nicht verifiziert

- Echtes ODT aus einer anderen Quelle als LibreOffice
  (z. B. Google Docs-Export, OpenOffice) und sehr große
  Dokumente in GeoWrite (hostseitig 3.000 Absätze geprüft).
- Fußnoten, Textrahmen, Bildunterschriften (übersprungen);
  verankerte Bilder werden inline; SVG/EMF/WMF/GIF und
  externe Bilder übersprungen; max. 32 Bilder, max. 16
  Tabellenspalten; verschachtelte Tabellen abgeflacht;
  mehrere Absätze je Zelle mit „ / “ verbunden.
- Voraussetzungen in der Zielinstallation: `MINIZIP.GEO`,
  `PNGLIB.GEO`, `IJGJPEG.GEO` in `SYSTEM` (in der geprüften
  ENSEMBLE-Installation vorhanden); fehlen sie, lädt der
  Translator voraussichtlich gar nicht. Auf Johannes' System
  noch nicht getestet.
- Token-ID 16482 vor Upstream endgültig bestätigen.
- Export bewusst nicht unterstützt.

## Upload-Empfehlung

Repository `freegeos-odt-impex` besteht bereits; diese
Erweiterung ist **nicht hochgeladen** – erst nach Johannes'
Freigabe (und idealerweise seinem Test auf seinem System).
Später ggf. Upstream-PR an bluewaysw/pcgeos zusammen mit dem
DOCX-Translator.
