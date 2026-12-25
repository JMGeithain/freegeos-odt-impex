# Testbericht ODT-Import

Stand: 15.12.2026. Alle Angaben ehrlich: Was hier nicht geprüft
wurde, steht unten als offen.

## Host-Tests (Scanner-Kern)

`tests/hosttest.c` + `tests/run_tests.py`, gebaut mit
`gcc -O2 -o hosttest hosttest.c ../odtscan.c -lz`:
**45/45 OK** (Stand Bilder/Tabellen/Listen plus
Alt-Fehler-Fixes).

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
- `t14.odt`: **Regression Span-Überlauf** – 10 verschachtelte
  Spans (Stapel max. 8): Die ignorierten Spans 9/10 ändern
  die Formatierung nicht, und nach ihren End-Tags bleibt die
  Formatierung von Span 8 erhalten (mit dem alten Scanner
  fiel sie auf Span 7 zurück, gegengeprüft). Folgeabsatz
  unverändert.
- `t15` (Quelltext-Prüfung, hostseitig nicht ausführbar):
  `set_error_handler` in `manager.asm` springt bei
  MemAlloc-Fehlschlag nach `returnErr` und meldet AX=1;
  `DecodeJpeg` in `imptproc.goc` prüft Rückgabe und
  Null-Handle und überspringt das Bild dann (Rückgabe 0).
  Der echte Speichermangel-Fall ist damit nicht in GeoWrite
  nachgestellt, nur der Fehlerpfad im Code geprüft.

## Build

Library im FreeGEOS-Baum (`Library/Breadbox/Impex/ODT`) mit der
vorhandenen Werkzeugkette gebaut (pmake per flock
serialisiert), EXIT=0:
`odt.lib` 17.680 Byte, SHA256
`d07ea030f445dcd183d92ca642ccaf84d4a22410e53d560d7a6874e6fbb50e6d`;
`odtec.lib` 26.188 Byte, SHA256
`fc8df5cbc1ca04f851dfaeff12b1db463d02aee9f7d90dace6c814067cf492a0`.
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
- **Nach den Alt-Fehler-Fixes** (neue `odt.lib`, Hash oben):
  `TEST13.ODT` erneut per Auto-Detect importiert
  (`shots/23-t13-bilder.png`, `shots/24-t13-listen.png`):
  PNG- und JPEG-Bild sichtbar, Tabelle spaltig mit fetter
  Kopfzeile, Aufzählung mit Unterpunkt, nummerierte Liste
  1./2./Unterpunkte/3., Umlaute, Dokumentende erreicht,
  kein Absturz.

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
  Translator voraussichtlich gar nicht. Der Import (Stand
  Bilder/Tabellen/Listen) ist auf Johannes' System bestätigt;
  der neue Stand mit den beiden Alt-Fehler-Fixes ist dort
  noch nicht getestet.
- Token-ID 16482 vor Upstream endgültig bestätigen.
- Export bewusst nicht unterstützt.

## Upload-Empfehlung

Repository `freegeos-odt-impex` besteht bereits; diese
Erweiterung ist **nicht hochgeladen** – erst nach Johannes'
Freigabe (und idealerweise seinem Test auf seinem System).
Später ggf. Upstream-PR an bluewaysw/pcgeos zusammen mit dem
DOCX-Translator.

## Stand 25.12.2026: farbiger Text

Das Listenzeichen bekommt jetzt ein eigenes Zeichenformat; vorher
erbte es das des Textes davor.

`odt.lib` 18.296 Byte, SHA256
`82aa68c7b7510a3300eb7cb0c1c11d34fb5a22fd4b0a21dba466a0bcf4248046`;
`odtec.lib` 27.028 Byte, SHA256
`5ef64f67996956096ec0f0effa0b86e55a3a9a88283353f552ebe3358daf1431`.
Host-Tests 54/54. In GeoWrite geprüft (FreeGEOS CI-latest in DOSBox,
64K-Farben): Import mit Farben
(`shots/90-farben.png`). Die EC-Fassung ist gebaut, aber nicht
in GeoWrite getestet. Die benötigten Library-Protokolle sind
dieselben wie am 15.12.2026.

## Stand 25.12.2026 (abends): Korrekturen

- „€“ wurde als „?“ eingelesen.
- Zeilenumbrüche im Absatz (`text:line-break`) gingen verloren. Sie
  werden jetzt ein Absatzende, in Tabellenzellen ein Leerzeichen.
- Graustufen-JPEGs fehlten.
- Große JPEGs werden beim Einlesen auf das Doppelte der Anzeigegröße
  verkleinert, sonst droht „Document too big“ bei mehreren Fotos.

`odt.lib` 18.764 Byte, SHA256
`3de92b44c15158c9608e1700dd6230b3b6ecb7dc717a8e474740d2b60f16bc00`;
`odtec.lib` 27.704 Byte, SHA256
`5002cc2bfa6248efac87a80e14db8514fd7361ac27665a114f44180e2c0d7120`.
Host-Tests 56/56. In GeoWrite geprüft (FreeGEOS CI-latest, DOSBox,
64K-Farben), auch mit der EC-Fassung: Dokument mit acht PNG- und
JPEG-Bildern (`shots/91-euro-umbruch.png`).

