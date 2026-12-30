# Build-Anleitung ODT-Impex-Translator

Stand: 15.12.2026 – Library gebaut und in GeoWrite getestet.
Werkzeugkette wie beim DOCX-Import (dort ausführlich beschrieben):
FreeGEOS-Checkout + OpenWatcom-Snapshot 2020-12-01 unter
`~/workspace/freegeos-build/`, 32-Bit-Werkzeuge über
`qemu-i386`-Wrapper (statische Fassung unter
`~/workspace/freegeos-build/wrappers/qemu-i386` in den PATH).

## Umgebung

```bash
export WATCOM=$HOME/workspace/freegeos-build/watcom
export ROOT_DIR=$HOME/workspace/freegeos-build/pcgeos
export LOCAL_ROOT=$ROOT_DIR/Local
export PATH=$HOME/workspace/freegeos-build/wrappers:$WATCOM/binl64:$ROOT_DIR/bin:$PATH
```

Umgebungsvariablen nacheinander setzen (gleichzeitiges
`export A=.. PATH=$A/..` expandiert mit alten Werten).

## Translator einhängen und bauen

Quellen nach `Library/Breadbox/Impex/ODT/` kopieren (`odt.gp`,
`odt.rev`, `manager.asm`, `imptproc.goc`, `exptproc.goc`,
`odtscan.c`, `odtscan.h`, `local.mk`) und
`Installed/Library/Breadbox/Impex/ODT/Makefile` nach DOCX-Vorlage
anlegen (`GEODE=odt`, `OBJS=manager.obj imptproc.obj exptproc.obj`;
`odtscan.c` wird von `imptproc.goc` direkt eingebunden).

```bash
cd $ROOT_DIR/Installed/Library/Breadbox/Impex/ODT
pmake MAKE=$ROOT_DIR/bin/pmake full lib
```

Ergebnis 15.12.2026 (Bilder/Tabellen/Listen, plus
Alt-Fehler-Fixes JPEG-Fehlerpfad und Span-Überlauf), EXIT=0:
`odt.geo` 17.680 Byte (hier als `odt.lib`), SHA256
`d07ea030f445dcd183d92ca642ccaf84d4a22410e53d560d7a6874e6fbb50e6d`;
`odtec.geo` 26.188 Byte (`odtec.lib`), SHA256
`fc8df5cbc1ca04f851dfaeff12b1db463d02aee9f7d90dace6c814067cf492a0`.
Bei Parallelbetrieb pmake mit
`flock /tmp/freegeos-build.lock -c '...'` serialisieren.
`odt.gp` bindet zusätzlich `extgraph`, `color`, `pnglib`,
`ijgjpeg` und eine `ASM_FIXED`-Resource ein.

Token-ID 16482 (`TLTX`): in den `.gp`-Dateien unter
`Library`/`Appl` nicht belegt (RTF=16431, MiniZip=16480,
DOCX=16481); vor Upstream endgültig klären.

## Zielumgebung und Test

Eigene Kopie der NC-Zielumgebung (`Local/gbuild/localpc`
nach `/tmp/odt-test/localpc` kopiert, gemeinsame Umgebung
unverändert), `odt.lib` als `SYSTEM\IMPEX\ODT.GEO` ablegen.
In `SYSTEM` der ENSEMBLE-Kopie vorhanden und Voraussetzung:
`MINIZIP.GEO`, `PNGLIB.GEO`, `IJGJPEG.GEO` (außerdem
`COLOR.GEO`, `EXTGRAPH.GEO`). Testdateien nach `DOCUMENT`,
per DOSBox mit `bin/basebox.conf`-Konfiguration (Autoexec:
`mount c:` auf die Kopie, `cd ENSEMBLE`, `GO`) unter Xvfb
starten, GeoWrite > Import. Screenshots in `shots/`
(17–19 und 23–24: Bilder/Tabelle/Listen).

## Erkenntnisse (aus dem DOCX-Bau übernommen)

- `odt.rev` ist Pflicht (Protokoll 6.0.0.0/4.0), sonst lädt
  Impex die Library nicht (IM-02).
- MiniZip-API ist MemHandle-basiert (`CInclude/unzip.h`).
- Scanner ruft Host-Funktionen direkt auf (Funktionszeiger
  hängen in GOC); große Puffer statisch.
- GeoWrite erwartet ein Seitenlayout im Transfer
  (`TTBH_pageSetup`), sonst KR-09.
- GEOS-Zeichensatz-Tabelle wie DOCX/RTF (`charset.goc`).

## Erkenntnisse Bilder/Tabellen/Listen (15.12.2026)

- **Grafik-Chains an den Transfer-Header anhängen:** Der
  Transfer-Header ist ein VMChainTree; `TT_RelocateGraphics`
  (`Library/Text/TextTrans/ttReplace.asm`) korrigiert beim
  Einfügen jede `VTG_vmChain` aus einer Tabelle direkt hinter
  dem `TextTransferBlockHeader`. `TextFinishWithClipboardObject`
  legt diese Tabelle nicht an – ohne sie wird die Chain mit
  leeren Werten überschrieben und das Bild verschwindet
  (Platz bleibt, Inhalt leer). `AttachGraphicChains` in
  `imptproc.goc` legt einen größeren Header-Block an, hängt
  die Grafik-Chains in Element-Array-Reihenfolge an und erhöht
  `VMCT_count`, damit der Baum-Kopierer sie mitkopiert.
- **Bitmap-Maße** stehen nicht am Anfang des VM-Blocks: erst
  `HugeArrayDirectory`, dann `CBitmap` (EditableBitmap).
  Lesen per `HugeArrayLockDir`; direktes `VMLock` + `Bitmap*`
  liefert falsche Maße und winzig skalierte Bilder.
- **Vorscan darf nicht extrahieren:** `UnzLocateFile` während
  des content.xml-Vorscans zerstört dessen Strom; alle
  weiteren Bilder gingen verloren. Erst hrefs sammeln, nach
  dem Vorscan dekodieren (`DecodeCollectedImages`).
- JPEG braucht `set_error_handler` aus dem JPEG-Translator
  (nicht in `ijgjpeg.lib`); in `manager.asm` in einer Fixed
  Resource übernommen. Anders als die Vorlage meldet unsere
  Fassung einen MemAlloc-Fehlschlag mit Rückgabe 1 (Vorlage:
  Erfolg mit Null-Handle); `DecodeJpeg` überspringt das Bild
  dann, statt mit leerem Fehlerkontext weiterzulaufen.
- Span-Stapel (`odtscan.c`) fasst 8 Ebenen; tiefere Spans
  werden ignoriert, aber in `spanOverflow` mitgezählt, damit
  ihre End-Tags die Tiefe nicht senken (Regressionstest
  `tests/t14.odt`).
- Listen-Einzug: `VTPA_paraMargin` (erste Zeile, absolut)
  und `VTPA_leftMargin` (Folgezeilen) beide setzen, sonst
  wirkt der Einzug in GeoWrite nicht.
- Tabellen: Tabstopps im Absatzformat (`VisTextMaxParaAttr`,
  `VTPA_numberOfTabs` + `VTMPA_tabs[]`, Positionen in
  Punkten × 8).

## Nachtrag 30.12.2026: Export

- Zusätzlich in den Baum kopieren: `gwexp.c`, `gwexp.h`, `gwutil.c`,
  `gwodt.c`. `exptproc.goc` bindet sie ein. `mkmf` nimmt alle `*.c` ins
  Makefile auf; dort nur `*.goc` und `manager.asm` stehen lassen,
  sonst meldet glue doppelte Symbole.
- glue findet `static`-Funktionen nicht, darum das Makro `GWFN`.
- Lange feste Texte liegen über `GWCONST` im Code-Segment, damit
  dgroup klein bleibt.
- Die 32-Bit-Werkzeuge von OpenWatcom laufen auf einem normalen
  x86-64-Linux direkt, ohne `qemu-i386`.
