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

Ergebnis 15.12.2026, EXIT=0 im ersten Lauf:
`odt.geo` 8.322 Byte (hier als `odt.lib`), SHA256
`c2cd0cb47a62d7fe7ee5a5bf230ab1882c10c6367c1540c8f0da03ea5bee4cc4`;
`odtec.geo` 12.062 Byte (`odtec.lib`), SHA256
`78a6ea2a27b232197ac0ea68e391d6b005f5aa7965a00bd18698ae710c693b5f`.

Token-ID 16482 (`TLTX`): in den `.gp`-Dateien unter
`Library`/`Appl` nicht belegt (RTF=16431, MiniZip=16480,
DOCX=16481); vor Upstream endgültig klären.

## Zielumgebung und Test

NC-Zielumgebung unter `Local/gbuild/localpc/ENSEMBLE`
(per `buildbbx.pl` erzeugt, wie DOCX-Test), `odt.lib` als
`SYSTEM\IMPEX\ODT.GEO` ablegen (MiniZip/zlib sind in `SYSTEM`
vorhanden), Testdateien nach `DOCUMENT`, per DOSBox mit
`bin/basebox.conf`-Konfiguration (Autoexec: `mount c:` auf
`localpc`, `cd ENSEMBLE`, `GO`) unter Xvfb starten, GeoWrite >
Import. Screenshots in `shots/`.

## Erkenntnisse (aus dem DOCX-Bau übernommen)

- `odt.rev` ist Pflicht (Protokoll 6.0.0.0/4.0), sonst lädt
  Impex die Library nicht (IM-02).
- MiniZip-API ist MemHandle-basiert (`CInclude/unzip.h`).
- Scanner ruft Host-Funktionen direkt auf (Funktionszeiger
  hängen in GOC); große Puffer statisch.
- GeoWrite erwartet ein Seitenlayout im Transfer
  (`TTBH_pageSetup`), sonst KR-09.
- GEOS-Zeichensatz-Tabelle wie DOCX/RTF (`charset.goc`).
