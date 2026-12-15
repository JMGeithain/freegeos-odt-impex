# ODT-Import für GeoWrite (FreeGEOS)

Impex-Text-Translator, der OpenDocument-Text-Dokumente (`.odt`,
LibreOffice/OpenOffice) direkt in GeoWrite importiert:
Datei > Importieren > „OpenDocument Text (ODT)“ oder Auto-Detect.
GeoWrite selbst muss nicht geändert werden; die Library gehört
nach `SYSTEM\IMPEX` (als `ODT.GEO`).

Analog zum DOCX-Import
([freegeos-docx-impex](https://github.com/JMGeithain/freegeos-docx-impex)):
ZIP stromweise über MiniZip/zlib lesen, `content.xml` mit
Streaming-Scanner auswerten, kein XML-Parser nötig.

## Umfang

- Erkennung über ZIP-Signatur, `mimetype`-Eintrag
  (`application/vnd.oasis.opendocument.text`) und `content.xml`;
  DOCX und andere ZIPs werden sauber abgelehnt.
- Absätze (`text:p`), Überschriften (`text:h` mit
  `text:outline-level`, auch Heading-Stile), Spans (`text:span`,
  `text:a`), `text:tab`, `text:line-break`, `text:s`.
- **Listen** mit echten Labels aus den Listenstilen
  (`text:list-style`, Bullet- und Number-Ebenen): Nummerierung
  1/a/A/i/I mit Präfix/Suffix, Startwerten, verschachtelten
  Ebenen, `text:continue-numbering`, Einzug je Ebene.
- **Tabellen als echte Spalten**: jede Zeile ein Absatz, Zellen
  durch Tab getrennt, Tabstopps aus den Spaltenbreiten
  (absolut/relativ, auf Textbreite skaliert), Kopfzeile
  (`table:table-header-rows`) fett, Zellenformatierung bleibt.
- **Bilder** (PNG und JPEG, eingebettet unter `Pictures/`):
  Vorscan sammelt die Bildereignisse, Bilder werden per
  MiniZip in eine Temp-Datei extrahiert, mit pnglib/ijgjpeg
  dekodiert und als Inline-Grafik in Frame-Größe (auf
  Textbreite begrenzt) eingefügt. Max. 32 Bilder.
- Formatierung aus benannten Stilen (`styles.xml`) und
  Automatikstilen (`content.xml`), inkl. Elternstilen:
  fett/kursiv/unterstrichen, Schriftgröße, Ausrichtung
  (links/zentriert/rechts/Blocksatz).
- UTF-8 → GEOS-Zeichensatz, Umlaute/ß korrekt.
- Nur Import; Export meldet sauber „nicht unterstützt“.
- Fehlerfälle (kein ZIP, kein ODT, defekt) geben eine Meldung
  statt abzustürzen.

Grenzen: Fußnoten, Textrahmen-/Anmerkungsinhalte und
Bildunterschriften werden übersprungen; verankerte Bilder
werden inline eingefügt; SVG/EMF/WMF/GIF und externe Bilder
werden übersprungen; verschachtelte Tabellen werden in die
Zelle abgeflacht, mehrere Absätze je Zelle mit „ / “
verbunden; max. 16 Tabellenspalten; Seitenlayout des
Originals wird nicht übernommen.

## Dateien

| Datei | Inhalt |
|---|---|
| `odt.gp`, `odt.rev` | Geode-Definition, Token `TLTX`, ID 16482 |
| `manager.asm` | InfoResource „OpenDocument Text (ODT)“, `*.odt`, plus JPEG-`set_error_handler` (Fixed Resource) |
| `imptproc.goc` | Erkennung + Import (MiniZip, Textobjekt) |
| `exptproc.goc` | Export-Stub (nicht unterstützt) |
| `odtscan.c/.h` | Portabler Streaming-Scanner (host-testbar) |
| `odt.lib`, `odtec.lib` | Gebaute Library (normal / EC) |
| `tests/` | Host-Tests mit echten .odt-Dateien |
| `shots/` | Screenshots aus GeoWrite (Basebox/DOSBox) |

## Bauen und Installieren

1. Ordner in den FreeGEOS-Baum kopieren:
   `Library/Breadbox/Impex/ODT/` und Makefile unter
   `Installed/Library/Breadbox/Impex/ODT/` (Vorlage DOCX/RTF).
2. Mit den FreeGEOS-Werkzeugen bauen, Details in `BUILD.md`.
3. Ergebnis `odt.lib` als `SYSTEM\IMPEX\ODT.GEO` in die
   Zielinstallation kopieren. Voraussetzungen in `SYSTEM`:
   `MINIZIP.GEO`, `PNGLIB.GEO` und `IJGJPEG.GEO` (alle in der
   geprüften FreeGEOS-ENSEMBLE-Installation vorhanden und von
   den PNG-/JPEG-Translatoren genutzt). Fehlt eine davon,
   lädt der Translator voraussichtlich gar nicht.
4. GeoWrite starten, Datei > Importieren, `.odt` wählen.

## Stand

15.12.2026: um Bilder (PNG/JPEG), echte Tabellen-Spalten und
Listen-Labels erweitert. Library gebaut (`odt.lib` 17.604 Byte,
SHA256
`aaef90e45fa60587fd1a9e169c70236d7ca87940c382a4419647b6798e066f77`;
EC-Fassung `odtec.lib` 26.076 Byte, SHA256
`a66e0cc602e8d4509a59a47e169ae5e9e4bcbf3a2603e74e4804bf0112954b96`)
und in einer eigenen ENSEMBLE-Kopie in GeoWrite getestet:
LibreOffice-ODT `tests/t13-lo.odt` mit PNG- und JPEG-Bild
(sichtbar, Frame-Größe), Tabelle 3 Spalten × Kopfzeile + 3
Zeilen spaltig, Aufzählung und nummerierte Liste mit
Unterpunkten und Einzug, Umlaute. Host-Tests 38/38.
Details: `BUILD.md`, `TESTBERICHT.md`, Screenshots
`shots/17-t13-bilder.png`, `shots/18-t13-tabelle-listen.png`,
`shots/19-t7-listen.png`. Kein GitHub-Upload (Entscheidung
bei Johannes).

## Lizenz

Apache 2.0 (wie FreeGEOS). ZIP-Lesen über die vorhandene
MiniZip/zlib (`Library/Breadbox/MiniZip`, `Library/Breadbox/zlib`).

Alle Quelldateien sind ausführlich auf Deutsch kommentiert: Jede
größere Datei beginnt mit einer Leseanleitung, und die einzelnen
Programmierschritte sind verständlich erklärt.
