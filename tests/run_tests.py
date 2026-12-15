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
      'xmlns:fo="urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0"')

def odt(path, body, autostyles="", styles=""):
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

print("FEHLER:", len(fails))
sys.exit(1 if fails else 0)
