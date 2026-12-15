# ODT-Import für GeoWrite (FreeGEOS) – MVP

Impex-Text-Translator, der OpenDocument-Text-Dokumente (`.odt`,
LibreOffice/OpenOffice) direkt in GeoWrite importiert:
Datei > Importieren > „OpenDocument Text (ODT)“ oder Auto-Detect.
GeoWrite selbst muss nicht geändert werden; die Library gehört
nach `SYSTEM\IMPEX` (als `ODT.GEO`).

Analog zum DOCX-Import
([freegeos-docx-impex](https://github.com/JMGeithain/freegeos-docx-impex)):
ZIP stromweise über MiniZip/zlib lesen, `content.xml` mit
Streaming-Scanner auswerten, kein XML-Parser nötig.

## Umfang (MVP)

- Erkennung über ZIP-Signatur, `mimetype`-Eintrag
  (`application/vnd.oasis.opendocument.text`) und `content.xml`;
  DOCX und andere ZIPs werden sauber abgelehnt.
- Absätze (`text:p`), Überschriften (`text:h` mit
  `text:outline-level`, auch Heading-Stile), Spans (`text:span`,
  `text:a`), Listen (`text:list`/`text:list-item`, verschachtelt,
  Einzug + Aufzählungszeichen), Tabellen (Zellen als Absätze mit
  Tab), `text:tab`, `text:line-break`, `text:s`.
- Formatierung aus benannten Stilen (`styles.xml`) und
  Automatikstilen (`content.xml`), inkl. Elternstilen:
  fett/kursiv/unterstrichen, Schriftgröße, Ausrichtung
  (links/zentriert/rechts/Blocksatz).
- UTF-8 → GEOS-Zeichensatz, Umlaute/ß korrekt.
- Nur Import; Export meldet sauber „nicht unterstützt“.
- Fehlerfälle (kein ZIP, kein ODT, defekt) geben eine Meldung
  statt abzustürzen.

Nicht im MVP: Bilder, Fußnoten, Textrahmen-/Anmerkungsinhalte
(werden übersprungen), exakte Listen-Nummerierung, Seitenlayout
des Originals.

## Dateien

| Datei | Inhalt |
|---|---|
| `odt.gp`, `odt.rev` | Geode-Definition, Token `TLTX`, ID 16482 |
| `manager.asm` | InfoResource „OpenDocument Text (ODT)“, `*.odt` |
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
   Zielinstallation kopieren. MiniZip/zlib müssen dort vorhanden
   sein (werden mit FreeGEOS ausgeliefert, GeoZip nutzt sie).
4. GeoWrite starten, Datei > Importieren, `.odt` wählen.

## Stand

15.12.2026: Library gebaut (`odt.lib` 8.322 Byte, SHA256
`c2cd0cb47a62d7fe7ee5a5bf230ab1882c10c6367c1540c8f0da03ea5bee4cc4`;
EC-Fassung `odtec.lib` 12.062 Byte, SHA256
`78a6ea2a27b232197ac0ea68e391d6b005f5aa7965a00bd18698ae710c693b5f`)
und in der FreeGEOS-Zielumgebung in GeoWrite getestet: echtes
LibreOffice-ODT (Überschrift, Fett/Kursiv/Unterstrichen, Umlaute,
Listen, Tabelle, Ausrichtung, Link), DOCX als Negativtest sauber
abgelehnt. Host-Tests 16/16. Details: `BUILD.md`,
`TESTBERICHT.md`, Screenshots in `shots/`.

## Lizenz

Apache 2.0 (wie FreeGEOS). ZIP-Lesen über die vorhandene
MiniZip/zlib (`Library/Breadbox/MiniZip`, `Library/Breadbox/zlib`).
