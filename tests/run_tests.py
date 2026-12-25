#!/usr/bin/env python3
"""Erzeugt echte .odt-Testdokumente und prueft den Scanner-Kern.
Vorher bauen: gcc -O2 -o hosttest hosttest.c ../odtscan.c -lz"""
import subprocess, sys, zipfile, os
HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(HERE, "hosttest")
NS = ('xmlns:office="urn:oasis:names:tc:opendocument:xmlns:office:1.0" '
      'xmlns:style="urn:oasis:names:tc:opendocument:xmlns:style:1.0" '
      'xmlns:text="urn:oasis:names:tc:opendocument:xmlns:text:1.0" '
      'xmlns:table="urn:oasis:names:tc:opendocument:xmlns:table:1.0" '
      'xmlns:draw="urn:oasis:names:tc:opendocument:xmlns:drawing:1.0" '
      'xmlns:svg="urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0" '
      'xmlns:xlink="http://www.w3.org/1999/xlink" '
      'xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"')

def odt(path, body, autostyles="", styles="", extra=None):
    content = ('<?xml version="1.0" encoding="UTF-8"?>'
               f'<office:document-content {NS} office:version="1.2">'
               f'<office:automatic-styles>{autostyles}</office:automatic-styles>'
               f'<office:body><office:text>{body}</office:text></office:body>'
               '</office:document-content>')
    stylesxml = ('<?xml version="1.0" encoding="UTF-8"?>'
                 f'<office:document-styles {NS} office:version="1.2">'
                 f'<office:styles>{styles}</office:styles>'
                 '</office:document-styles>')
    with zipfile.ZipFile(path, "w") as z:
        z.writestr(zipfile.ZipInfo("mimetype"),
                   "application/vnd.oasis.opendocument.text",
                   compress_type=zipfile.ZIP_STORED)
        z.writestr("content.xml", content, compress_type=zipfile.ZIP_DEFLATED)
        z.writestr("styles.xml", stylesxml, compress_type=zipfile.ZIP_DEFLATED)
        z.writestr("META-INF/manifest.xml", "<manifest:manifest/>")
        for name, data in (extra or {}).items():
            z.writestr(name, data)

def run(path):
    r = subprocess.run([BIN, path], capture_output=True, text=True)
    return r.returncode, r.stdout

fails = []
def check(name, cond, out=""):
    print(("OK  " if cond else "FAIL"), name)
    if not cond:
        fails.append(name); print(out)

# 1: Ueberschrift (benannter Stil aus styles.xml + Automatikstil),
#    Formatierung, Umlaute, Tab/Leerzeichen/Zeilenumbruch
p = os.path.join(HERE, "t1.odt")
odt(p,
    '<text:h text:outline-level="1" text:style-name="P1">Überschrift ß</text:h>'
    '<text:p text:style-name="P2">Normal &amp; '
    '<text:span text:style-name="T1">kursiv äöü</text:span>'
    '<text:tab/>nach Tab<text:s text:c="3"/>Ende<text:line-break/>Neue Zeile</text:p>',
    autostyles=
    '<style:style style:name="P1" style:family="paragraph" style:parent-style-name="Heading_20_1">'
    '<style:paragraph-properties fo:text-align="center"/></style:style>'
    '<style:style style:name="P2" style:family="paragraph"/>'
    '<style:style style:name="T1" style:family="text">'
    '<style:text-properties fo:font-style="italic" style:text-underline-style="solid"/></style:style>',
    styles=
    '<style:style style:name="Heading_20_1" style:family="paragraph">'
    '<style:text-properties fo:font-size="16pt" fo:font-weight="bold"/></style:style>')
rc, out = run(p)
check("t1 rc", rc == 0, out)
check("t1 heading+center", "head=1" in out and "just=1" in out, out)
check("t1 bold sz32 (Elternstil)", "b=1 i=0 u=0 sz=32" in out, out)
check("t1 umlaute geos", "<86>berschrift <A7>" in out and "<8A><9A><9F>" in out, out)
check("t1 italic underline", "i=1 u=1" in out, out)
check("t1 entity+tab+s+break", "Normal & " in out and "nach Tab" in out
      and "Neue Zeile" in out, out)

# 2: Liste (verschachtelt) + Tabelle
p = os.path.join(HERE, "t2.odt")
odt(p,
    '<text:list><text:list-item><text:p>Erstens</text:p>'
    '<text:list><text:list-item><text:p>Unterpunkt</text:p></text:list-item></text:list>'
    '</text:list-item><text:list-item><text:p>Zweitens</text:p></text:list-item></text:list>'
    '<table:table><table:table-row>'
    '<table:table-cell><text:p>A1</text:p></table:table-cell>'
    '<table:table-cell><text:p>B1</text:p></table:table-cell>'
    '</table:table-row></table:table>')
rc, out = run(p)
check("t2 liste", "list=0" in out and "list=1" in out and "Erstens" in out
      and "Zweitens" in out, out)
check("t2 tabelle", "tbl=1" in out and "A1" in out and "B1" in out, out)

# 3: grosses Dokument (Streaming)
p = os.path.join(HERE, "t3.odt")
odt(p, "".join(f'<text:p>Absatz {i} mit etwas Text zum Fuellen.</text:p>'
               for i in range(3000)))
rc, out = run(p)
check("t3 gross", rc == 0 and "Absatz 2999" in out, out[-500:])

# 4: DOCX als Negativtest (ZIP ohne ODT-mimetype)
p = os.path.join(HERE, "t4.docx")
with zipfile.ZipFile(p, "w") as z:
    z.writestr("[Content_Types].xml", "<Types/>")
    z.writestr("word/document.xml", "<w:document/>")
rc, out = run(p)
check("t4 docx abgelehnt", rc != 0 and "ERROR" in out, out)

# 5: defekte Datei / kein ZIP
p = os.path.join(HERE, "t5.odt")
open(p, "wb").write(b"Das ist kein ZIP, nur Text.")
rc, out = run(p)
check("t5 kein zip", rc != 0 and "not-zip" in out, out)

# 6: abgeschnittenes ZIP
p = os.path.join(HERE, "t6.odt")
odt(p, '<text:p>Test</text:p>')
data = open(p, "rb").read()
open(p, "wb").write(data[:len(data)//2])
rc, out = run(p)
check("t6 abgeschnitten kein Absturz", "ERROR" in out or "RC=" in out, out)

# 7: echtes LibreOffice-ODT (t7-lo.odt, von LibreOffice geschrieben):
# Ueberschriften, Fett/Kursiv/Unterstrichen, Listen, Tabelle, Link.
p = os.path.join(HERE, "t7-lo.odt")
rc, out = run(p)
check("t7 libreoffice rc", rc == 0, out)
check("t7 ueberschrift+umlaute", "head=1" in out and "Gr<9F><A7>e aus Geithain" in out, out)
check("t7 liste", "list=0" in out and "Erster Punkt mit <9F>" in out, out)
check("t7 tabelle+link", "Spalte A" in out and "Link zu GitHub" in out, out)
check("t7 ausrichtung", "just=1" in out and "just=2" in out, out)

# 8: Listen - Nummerierung mit Zaehlern, Startwert, Fortsetzung,
#    Aufzaehlung, verschachtelte Ebene, roemisch/Buchstaben
p = os.path.join(HERE, "t8.odt")
odt(p,
    '<text:list text:style-name="Num"><text:list-item><text:p>Eins</text:p></text:list-item>'
    '<text:list-item><text:p>Zwei</text:p>'
    '<text:list><text:list-item><text:p>Unter a</text:p></text:list-item>'
    '<text:list-item><text:p>Unter b</text:p></text:list-item></text:list></text:list-item>'
    '<text:list-item><text:p>Drei</text:p></text:list-item></text:list>'
    '<text:list text:style-name="Num" text:continue-numbering="true">'
    '<text:list-item><text:p>Vier (Fortsetzung)</text:p></text:list-item></text:list>'
    '<text:list text:style-name="Start5">'
    '<text:list-item><text:p>Fuenf</text:p></text:list-item>'
    '<text:list-item text:start-value="9"><text:p>Neun</text:p></text:list-item></text:list>'
    '<text:list text:style-name="Bul"><text:list-item><text:p>Punkt</text:p></text:list-item></text:list>'
    '<text:list><text:list-item><text:p>Ohne Stil</text:p></text:list-item></text:list>',
    autostyles=
    '<text:list-style style:name="Num">'
    '<text:list-level-style-number text:level="1" style:num-format="1" style:num-suffix="."/>'
    '<text:list-level-style-number text:level="2" style:num-format="a" style:num-suffix=")"/>'
    '</text:list-style>'
    '<text:list-style style:name="Start5">'
    '<text:list-level-style-number text:level="1" style:num-format="i" text:start-value="5" style:num-suffix="."/>'
    '</text:list-style>'
    '<text:list-style style:name="Bul">'
    '<text:list-level-style-bullet text:level="1" text:bullet-char="–"/>'
    '</text:list-style>')
rc, out = run(p)
check("t8 nummerierung", "label=[1. ]" in out and "label=[2. ]" in out
      and "label=[3. ]" in out, out)
check("t8 unterebene buchstaben", "list=1" in out and "label=[a) ]" in out
      and "label=[b) ]" in out, out)
check("t8 fortsetzung", "label=[4. ]" in out, out)
check("t8 startwert roemisch", "label=[v. ]" in out and "label=[ix. ]" in out, out)
check("t8 aufzaehlung", "label=[<D0> ]" in out and "label=[<A5> ]" in out, out)

# 9: Tabelle - Spaltenbreiten/Tabstopps, Kopfzeile fett, Zellen per Tab,
#    mehrere Absaetze je Zelle, leere/wiederholte/verdeckte Zellen
p = os.path.join(HERE, "t9.odt")
odt(p,
    '<table:table table:style-name="Tab">'
    '<table:table-column table:style-name="C1"/>'
    '<table:table-column table:style-name="C2"/>'
    '<table:table-column table:style-name="C3"/>'
    '<table:table-header-rows><table:table-row>'
    '<table:table-cell><text:p>Name</text:p></table:table-cell>'
    '<table:table-cell><text:p>Ort</text:p></table:table-cell>'
    '<table:table-cell><text:p>Zahl</text:p></table:table-cell>'
    '</table:table-row></table:table-header-rows>'
    '<table:table-row>'
    '<table:table-cell><text:p>Änne</text:p><text:p>zweite Zeile</text:p></table:table-cell>'
    '<table:table-cell><text:p>Geithain</text:p></table:table-cell>'
    '<table:table-cell table:number-columns-repeated="1"><text:p>42</text:p></table:table-cell>'
    '</table:table-row>'
    '<table:table-row>'
    '<table:table-cell/><table:covered-table-cell/>'
    '<table:table-cell><text:p>Ende</text:p></table:table-cell>'
    '</table:table-row></table:table>',
    autostyles=
    '<style:style style:name="Tab" style:family="table">'
    '<style:table-properties style:width="6in"/></style:style>'
    '<style:style style:name="C1" style:family="table-column">'
    '<style:table-column-properties style:column-width="2in"/></style:style>'
    '<style:style style:name="C2" style:family="table-column">'
    '<style:table-column-properties style:column-width="3in"/></style:style>'
    '<style:style style:name="C3" style:family="table-column">'
    '<style:table-column-properties style:column-width="1in"/></style:style>')
rc, out = run(p)
check("t9 tabstopps", "tabs=2 144 360" in out, out)
check("t9 kopfzeile fett", "hdr=1" in out and "b=1" in out and "Name" in out, out)
check("t9 zellen tab", "[<09>]" in out and "Geithain" in out and "42" in out, out)
check("t9 mehr absaetze zelle", " / " in out and "zweite Zeile" in out, out)
check("t9 leere zellen", out.count("tbl=1") == 3 and "Ende" in out, out)

# 10: Bilder - Vorscan (href + Masse) und Hauptpass in gleicher
#     Reihenfolge; externes Bild und Anmerkung werden uebersprungen
p = os.path.join(HERE, "t10.odt")
odt(p,
    '<text:p>Vorher</text:p>'
    '<text:p><draw:frame svg:width="2in" svg:height="1in">'
    '<draw:image xlink:href="Pictures/bild%201.png"/></draw:frame></text:p>'
    '<text:p>Mitte <draw:frame svg:width="3cm" svg:height="2cm">'
    '<draw:image xlink:href="Pictures/foto.jpg"><svg:title>Titel</svg:title>'
    '</draw:image></draw:frame> danach</text:p>'
    '<text:p><draw:frame svg:width="1in" svg:height="1in">'
    '<draw:image xlink:href="https://example.org/x.png"/></draw:frame></text:p>'
    '<office:annotation><draw:frame><draw:image xlink:href="Pictures/geheim.png"/>'
    '</draw:frame></office:annotation>'
    '<text:p>Nachher</text:p>',
    extra={"Pictures/bild 1.png": b"\x89PNG", "Pictures/foto.jpg": b"\xff\xd8"})
rc, out = run(p)
check("t10 vorscan", "IMGREF Pictures/bild 1.png 144x72" in out
      and "IMGREF Pictures/foto.jpg 85x56" in out, out)
check("t10 hauptpass reihenfolge",
      out.index("IMAGE 144x72") < out.index("IMAGE 85x56")
      and out.count("IMAGE ") == 2, out)
check("t10 extern/annotation uebersprungen",
      "example.org" not in out and "geheim" not in out and "Nachher" in out, out)

# 11: verschachtelte Tabelle wird in die Zelle abgeflacht,
#     Liste in Zelle behaelt ihr Label
p = os.path.join(HERE, "t11.odt")
odt(p,
    '<table:table><table:table-column/><table:table-column/>'
    '<table:table-row><table:table-cell><text:p>Aussen</text:p>'
    '<table:table><table:table-row><table:table-cell><text:p>Innen1</text:p>'
    '</table:table-cell><table:table-cell><text:p>Innen2</text:p>'
    '</table:table-cell></table:table-row></table:table></table:table-cell>'
    '<table:table-cell><text:list text:style-name="N">'
    '<text:list-item><text:p>Punkt in Zelle</text:p></text:list-item>'
    '</text:list></table:table-cell></table:table-row></table:table>',
    autostyles=
    '<text:list-style style:name="N">'
    '<text:list-level-style-number text:level="1" style:num-format="1" style:num-suffix="."/>'
    '</text:list-style>')
rc, out = run(p)
check("t11 verschachtelt abgeflacht", rc == 0 and "Innen1" in out
      and "Innen2" in out and out.count("tbl=1") == 1, out)
check("t11 liste in zelle", "1. " in out and "Punkt in Zelle" in out, out)

# 12: LibreOffice-Datei t7 - Listen jetzt mit echten Labels
rc, out = run(os.path.join(HERE, "t7-lo.odt"))
check("t12 t7 labels", "label=[<A5> ]" in out and "label=[1. ]" in out
      and "label=[2. ]" in out, out)
check("t12 t7 tabstopps", "tabs=1" in out, out)

# 13: echtes LibreOffice-ODT mit eingebettetem PNG + JPEG, Tabelle
#     3x4 mit Kopfzeile, Aufzaehlung + nummerierte Liste (t13-lo.odt,
#     von LibreOffice geschrieben, Bilder in Pictures/)
rc, out = run(os.path.join(HERE, "t13-lo.odt"))
check("t13 libreoffice rc", rc == 0, out)
check("t13 bilder vorscan+hauptpass",
      out.count("IMGREF Pictures/") == 2 and ".png 239x119" in out
      and ".jpg 180x90" in out and "IMAGE 239x119" in out
      and "IMAGE 180x90" in out, out)
check("t13 tabelle kopf+spalten", "hdr=1" in out and "tabs=2 173 286" in out
      and "Bemerkung" in out and "Geithain" in out, out)
check("t13 listen", "label=[<A5> ]" in out and "label=[1. ]" in out
      and "label=[3. ]" in out and "Unterpunkt zwei" in out, out)

# 14: Regression Span-Ueberlauf - mehr als 8 verschachtelte Spans.
# Die Spans 1-4 schalten fett/kursiv/unterstrichen/20pt ein, die
# Spans 5-8 schalten alles wieder aus bzw. auf 8pt. Span 9 und 10
# liegen jenseits des Stapels (max. 8) und werden ignoriert; ihre
# End-Tags duerfen die Tiefe nicht senken, sonst faellt MITTE auf
# die Formatierung von Span 7 zurueck (unterstrichen, 20pt).
p = os.path.join(HERE, "t14.odt")
def span(style, inner):
    return f'<text:span text:style-name="{style}">{inner}</text:span>'
inner = span("OvB", span("OvI", "TIEF")) + "MITTE"
for st in ("S8", "NoU", "NoI", "NoB"):
    inner = span(st, inner)
inner = "OBEN" + inner + "DANACH"
for st in ("S20", "U", "I", "B"):
    inner = span(st, inner)
odt(p, f'<text:p>{inner}</text:p><text:p>Normal '
       '<text:span text:style-name="B">fett</text:span> weiter</text:p>',
    autostyles=
    '<style:style style:name="B" style:family="text">'
    '<style:text-properties fo:font-weight="bold"/></style:style>'
    '<style:style style:name="I" style:family="text">'
    '<style:text-properties fo:font-style="italic"/></style:style>'
    '<style:style style:name="U" style:family="text">'
    '<style:text-properties style:text-underline-style="solid"/></style:style>'
    '<style:style style:name="S20" style:family="text">'
    '<style:text-properties fo:font-size="20pt"/></style:style>'
    '<style:style style:name="NoB" style:family="text">'
    '<style:text-properties fo:font-weight="normal"/></style:style>'
    '<style:style style:name="NoI" style:family="text">'
    '<style:text-properties fo:font-style="normal"/></style:style>'
    '<style:style style:name="NoU" style:family="text">'
    '<style:text-properties style:text-underline-style="none"/></style:style>'
    '<style:style style:name="S8" style:family="text">'
    '<style:text-properties fo:font-size="8pt"/></style:style>'
    '<style:style style:name="OvB" style:family="text">'
    '<style:text-properties fo:font-weight="bold" fo:font-size="30pt"/></style:style>'
    '<style:style style:name="OvI" style:family="text">'
    '<style:text-properties fo:font-style="italic"/></style:style>')
rc, out = run(p)
check("t14 rc+oben", rc == 0 and "RUN b=1 i=1 u=1 sz=40 [OBEN]" in out, out)
check("t14 ueberlauf ignoriert", "RUN b=0 i=0 u=0 sz=16 [TIEF]" in out, out)
check("t14 mitte bleibt span8", "RUN b=0 i=0 u=0 sz=16 [MITTE]" in out, out)
check("t14 danach aussen", "RUN b=1 i=1 u=1 sz=40 [DANACH]" in out, out)
check("t14 folgeabsatz ok", "RUN b=1 i=0 u=0 sz=0 [fett]" in out, out)

# 15: JPEG-Fehlerpfad (hostseitig nur als Quelltext-Pruefung):
# set_error_handler muss MemAlloc-Fehlschlag mit AX=1 melden
# (returnErr), DecodeJpeg muss darauf mit Bild ueberspringen
# (return 0) reagieren und das Null-Handle mitpruefen.
asm = open(os.path.join(HERE, "..", "manager.asm")).read()
goc = open(os.path.join(HERE, "..", "imptproc.goc")).read()
check("t15 asm meldet speichermangel",
      "jz\treturnErr" in asm and "returnErr:" in asm
      and "mov\tax, 1" in asm, asm[-2000:])
check("t15 decodejpeg ueberspringt bild",
      "errorHandlerContext = 0;" in goc
      and "errorHandlerContext) {" in goc
      and "jpeg_destroy_decompress(&cinfo);" in goc, goc[:2000])

# 16: Schriftfarben: Span, Elternstil, "automatisch", Weiss,
# Listenlabel, Tabellenzelle, Link
def ts(name, props, parent=""):
    par = f' style:parent-style-name="{parent}"' if parent else ""
    return (f'<style:style style:name="{name}" style:family="text"{par}>'
            f'<style:text-properties {props}/></style:style>')
p = os.path.join(HERE, "t16.odt")
odt(p, '<text:p text:style-name="PBlau">Absatz<text:span text:style-name="TRot">Rot</text:span>'
       '<text:span text:style-name="TFett">Fett</text:span>'
       '<text:span text:style-name="TAuto">Auto</text:span>'
       '<text:span text:style-name="TWeiss">Weiss</text:span>'
       '<text:a text:style-name="Link">Verweis</text:a></text:p>'
       '<text:p>Schwarz</text:p>'
       '<text:list text:style-name="L1"><text:list-item><text:p text:style-name="PBlau">Punkt</text:p></text:list-item></text:list>'
       '<table:table><table:table-column/><table:table-column/><table:table-row>'
       '<table:table-cell><text:p text:style-name="PBlau">Zelle</text:p></table:table-cell>'
       '<table:table-cell><text:p><text:span text:style-name="TRot">ZelleRot</text:span></text:p></table:table-cell>'
       '</table:table-row></table:table>',
    ts("TRot", 'fo:color="#ff0000"') + ts("TFett", 'fo:font-weight="bold"')
    + ts("TAuto", 'fo:color="#00ff00" style:use-window-font-color="true"')
    + ts("TWeiss", 'fo:color="#ffffff"')
    + '<style:style style:name="PBlau" style:family="paragraph" style:parent-style-name="Basis"/>'
    + '<text:list-style style:name="L1"><text:list-level-style-number text:level="1" style:num-suffix="." style:num-format="1"/></text:list-style>',
    '<style:style style:name="Basis" style:family="paragraph"><style:text-properties fo:color="#2F5496"/></style:style>'
    + ts("Link", 'fo:color="#0563c1"'))
rc, out = run(p)
def lauf(text):          # Zeile des Laufs mit diesem Text
    return next((l for l in out.splitlines() if l.startswith("RUN") and l.endswith(f"[{text}]")), "")
check("t16 farbe am text", rc == 0 and "col=FF0000" in lauf("Rot"), out)
check("t16 elternstil", "col=2F5496" in lauf("Absatz") and "col=2F5496" in lauf("Fett"), out)
check("t16 auto und weiss schwarz", lauf("Auto") and "col=" not in lauf("Auto")
      and lauf("Weiss") and "col=" not in lauf("Weiss"), out)
check("t16 folgeabsatz schwarz", lauf("Schwarz") and "col=" not in lauf("Schwarz"), out)
check("t16 link", "col=0563C1" in lauf("Verweis"), out)
check("t16 listenlabel", "label=[1. ] col=2F5496" in out, out)
check("t16 tabellenzelle", "col=2F5496" in lauf("Zelle") and "col=FF0000" in lauf("ZelleRot"), out)

# 17: von LibreOffice geschriebenes ODT mit Farben (t17-lo.odt)
rc, out = run(os.path.join(HERE, "t17-lo.odt"))
check("t17 libreoffice farben", rc == 0 and "col=FF0000" in lauf("rot")
      and "col=0000FF" in lauf("blau") and "col=00B050" in lauf("hellgruen")
      and "col=ED7D31" in lauf("orange"), out)
check("t17 ueberschrift aus vorlage", "col=" in lauf("Farbiger Text in GeoWrite"), out)

# 18: Zeilenumbruch wird ein Absatzende, in Tabellen Leerzeichen; Euro
p = os.path.join(HERE, "t18.odt")
odt(p, '<text:p>eins<text:line-break/>zwei \u20ac</text:p>'
       '<table:table><table:table-column/><table:table-row><table:table-cell>'
       '<text:p>a<text:line-break/>b</text:p></table:table-cell></table:table-row></table:table>')
rc, out = run(p)
check("t18 umbruch+euro", rc == 0 and "[<0D>zwei <DB>]" in out and "<0A>" not in out, out)
check("t18 umbruch in tabelle", "[ b]" in out, out)

print("FEHLER:", len(fails))
sys.exit(1 if fails else 0)
