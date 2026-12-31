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
- Schriftfarbe (`fo:color`) aus benannten und Automatikstilen,
  inkl. Elternstilen, Spans und Links; auch
  Listenzeichen und Tabellenzellen. Echtfarben (RGB), weniger
  Farben rechnet der Treiber selbst um. Fast weißer Text wird
  schwarz, weil sein dunkler Hintergrund nicht mitkommt.
- UTF-8 → GEOS-Zeichensatz, Umlaute/ß korrekt.
- Export: siehe „Stand 30.12.2026“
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
| `odt.gp`, `odt.rev` | Geode-Definition, Token `TLTX`, ID 16506 (Hersteller-ID) |
| `manager.asm` | InfoResource „OpenDocument Text (ODT)“, `*.odt`, plus JPEG-`set_error_handler` (Fixed Resource) |
| `imptproc.goc` | Erkennung + Import (MiniZip, Textobjekt) |
| `exptproc.goc` | Export, siehe „Stand 30.12.2026“ |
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
Listen-Labels erweitert; der Import ist auf Johannes' System
bestätigt. Danach zwei Alt-Fehler behoben: `set_error_handler`
(`manager.asm`) meldet einen MemAlloc-Fehlschlag jetzt ehrlich
(Rückgabe 1 statt Erfolg mit Null-Handle), `DecodeJpeg`
überspringt das JPEG-Bild dann sauber; der Span-Stapel
(`odtscan.c`, max. 8) zählt ignorierte tiefere Spans in
`spanOverflow` mit, damit ihre End-Tags die Formatierung der
äußeren Spans nicht zu früh abfallen lassen. Library neu
gebaut (`odt.lib` 17.680 Byte, SHA256 `d07ea030f445dcd183d92ca642ccaf84d4a22410e53d560d7a6874e6fbb50e6d`;
EC-Fassung `odtec.lib` 26.188 Byte, SHA256 `fc8df5cbc1ca04f851dfaeff12b1db463d02aee9f7d90dace6c814067cf492a0`) und in
einer eigenen ENSEMBLE-Kopie in GeoWrite getestet:
LibreOffice-ODT `tests/t13-lo.odt` mit PNG- und JPEG-Bild
(sichtbar, Frame-Größe), Tabelle 3 Spalten × Kopfzeile + 3
Zeilen spaltig, Aufzählung und nummerierte Liste mit
Unterpunkten und Einzug, Umlaute. Host-Tests 45/45
(inkl. Span-Überlauf-Regression `t14`).
Details: `BUILD.md`, `TESTBERICHT.md`, Screenshots
`shots/23-t13-bilder.png`, `shots/24-t13-listen.png`.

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

## Lizenz

Apache 2.0 (wie FreeGEOS). ZIP-Lesen über die vorhandene
MiniZip/zlib (`Library/Breadbox/MiniZip`, `Library/Breadbox/zlib`).

Alle Quelldateien sind ausführlich auf Deutsch kommentiert: Jede
größere Datei beginnt mit einer Leseanleitung, und die einzelnen
Programmierschritte sind verständlich erklärt.

## Stand 30.12.2026: Export

GeoWrite: Datei > Anderes > Dokument exportieren, Format „OpenDocument Text (ODT)“.

Übernommen werden Text, Schrift (URW/Nimbus Roman, Sans, Mono und
Symbol unter dem PC-Namen, z. B. Times New Roman), Größe, Schnitte,
Farbe, Laufweite, Zeichenbreite, Ausrichtung, Einzüge, Abstände, Zeilenhöhe,
Tabstopps, Rahmen, Hintergrund, Spalten- und Seitenumbrüche,
Seitenformat, Felder (Seitenzahl, Datum) und Bilder im Text als PNG.

Datumsfelder werden mit ihrem Text und in den Dateieigenschaften
geschrieben. Das echte Erstellungs- und Änderungsdatum kennt nur ein
erweitertes GeoWrite; mit einem älteren steht dort der Tag des Exports.

Kopf- und Fußzeile kommen mit, wenn GeoWrite sie übergibt. Das kann nur
ein erweitertes GeoWrite (Feld `TTBH_headerFooter`); mit einem älteren
fehlen sie, sonst ändert sich nichts. Bei mehreren Abschnitten gelten
Kopf- und Fußzeile des Abschnitts mit dem meisten Text; ein Deckblatt
davor bleibt frei.

Nicht übernommen werden frei platzierte Grafik und Textrahmen:
GeoWrite übergibt sie beim Export nicht.
Das PC-Programm [gw2doc](https://github.com/JMGeithain/gw2doc) liest das
Dokument selbst und übernimmt sie.
Außerdem fehlen Namen der Formatvorlagen, Hyperlinks und abweichende
Seitenformate späterer Abschnitte.

| Datei | Zweck |
|---|---|
| `exptproc.goc` | Impex-Anbindung: liest das Transfer Item, schreibt ZIP und PNG |
| `gwexp.c/.h` | portabler Kern: läuft durch den Text |
| `gwodt.c` | schreibt ODT |
| `gwutil.c` | Schriftnamen, Farbraster, Zeichensatz |

Der Kern ist derselbe wie im PC-Programm `gw2doc`; die Teile unter
`GW_SHAPES` gelten nur dort.

`odt.lib` 38100 Byte, SHA256
`7053fac3bf1b0afe037c820e228f1318a6fc2c2d187e76dbee511f78796d38a3`;
`odtec.lib` 54076 Byte, SHA256
`01e30d298bba53d53d2916a4e784041a5c8c8c9f1dab9e96506326db181f6612`.

Geprüft in GeoWrite (FreeGEOS CI-latest vom 30.12.2026, DOSBox):
Import von `t11-lo.docx`, Export als DOCX und ODT, Ansicht in
LibreOffice; Vorlage „Report – Formal“ exportiert und mit `gw2doc`
verglichen (DOCX: Text und Formate gleich); DOCX wieder eingelesen. Die
EC-Fassung ist gebaut, aber nicht getestet. In Microsoft Word selbst
wurde nicht geprüft.
