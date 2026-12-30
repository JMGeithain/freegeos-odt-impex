/* gwexp.c - Kern des GeoWrite-Exports: durch den Text laufen.
 * Lizenz: Apache 2.0.
 *
 * Leseanleitung:
 * Diese Datei wird nicht einzeln uebersetzt, sondern eingebunden,
 * unter FreeGEOS von exptproc.goc, im PC-Programm von out_docx.c
 * und out_odt.c. Vorher legt GW_ODT fest, welches Format entsteht.
 * Benutzt wird von aussen nur GwExportDocx bzw. GwExportOdt.
 *
 * Der Text wird zweimal gelesen (Walk):
 *   1. Durchgang: Formate sammeln. ODT braucht alle benutzten
 *      Formate als Vorlagen, bevor der Text kommt.
 *   2. Durchgang: schreiben.
 * Bilder kommen erst danach, weil in ein ZIP immer nur ein
 * Eintrag zur Zeit geschrieben werden kann.
 */
#include "gwexp.h"
#ifdef GW_SHAPES                /* freie Objekte, nur im PC-Programm */
#include <math.h>
#include "gwshape.h"
#endif

/* Konstante Texte ins Code-Segment legen: Unter GEOS ist das
 * gemeinsame Datensegment (dgroup) knapp und immer im Speicher. */
#ifdef __GEOS__
#define GWCONST static const char __based(__segname("_CODE"))
#define GWFN                    /* glue findet static-Funktionen nicht */
#else
#define GWCONST static const char
#define GWFN static
#endif

#define GW_BUF        1024      /* Schreibpuffer */
#define GW_MAX_COMBO  500       /* verschiedene Absatzvorlagen */
#define GW_MAX_CHARS  400       /* verschiedene Zeichenvorlagen */
#define GW_MAX_IMAGES 200

/* Umbruch vor einem Absatz */
#define BRK_NONE 0
#define BRK_COL  1              /* Spalte (bei einer Spalte: Seite) */
#define BRK_PAGE 2              /* Seite (Abschnittswechsel) */
#define BRK_FIRST 3             /* kein Umbruch: Anfang des Haupttextes */
#define BRK_TOP  4              /* ebenso, Anfang eines anderen Teils */
/* Bei allen ausser BRK_NONE beginnt der Absatz ganz oben. Dort laesst
 * GeoWrite seinen Abstand nach oben weg, also auch der Export. */

/* Absatzvorlage: Absatzformat, Zeichenformat am Absatzanfang (gibt
 * leeren Absaetzen ihre Hoehe) und Umbruch davor. */
typedef struct { gwWord pa, ch; gwByte brk; } GwCombo;

/* Arbeitsspeicher eines Exports, vom Host angefordert */
typedef struct {
    char    buf[GW_BUF];
    unsigned len;
    int     err;                /* GW_..., bleibt nach dem ersten Fehler */
    GwPage  page;
    int     part;
    int     collect;            /* 1 = erster Durchgang */
    int     inPara, inRun;
    gwWord  runCh;              /* Zeichenformat des offenen Laufs */
    int     lastSpace;          /* ODT: letztes Zeichen war Leerzeichen */
    unsigned spaces;            /* ODT: gesammelte Leerzeichen */
    gwWord  chTok;              /* Token zu ch, GW_NONE = keins geladen */
    GwChar  ch;
    GwPara  pa;
    GwGraphic gr;
    unsigned comboCount, charCount, imageCount;
    unsigned partImage;         /* erstes Bild des laufenden Teils */
    GwCombo combo[GW_MAX_COMBO];
    gwWord  chars[GW_MAX_CHARS];
    gwWord  images[GW_MAX_IMAGES];
#ifdef GW_SHAPES
    unsigned shape[2];          /* naechstes Objekt: Kopfzeile, Text */
    unsigned shapeId;
#endif
} GwState;

static GwState *gw;

/* --- Ausgabe --- */

GWFN void Flush(void)
{
    if (gw->len && !gw->err && !GwHostWrite(gw->buf, gw->len))
        gw->err = GW_EWRITE;
    gw->len = 0;
}
GWFN void Putc(char c)
{
    if (gw->len >= GW_BUF) Flush();
    gw->buf[gw->len++] = c;
}
GWFN void Puts(const char *s)
{
    while (*s) Putc(*s++);
}
/* ganze Zahl dezimal */
GWFN void Num(long v)
{
    char t[24];
    int n = 0;
    if (v < 0) { Putc('-'); v = -v; }
    do { t[n++] = (char)('0' + (int)(v % 10)); v /= 10; } while (v);
    while (n) Putc(t[--n]);
}
/* Byte bzw. Farbe hexadezimal */
GWFN void Hex2(gwByte b)
{
    int i;
    for (i = 4; i >= 0; i -= 4) {
        int d = (b >> i) & 15;
        Putc((char)(d < 10 ? '0' + d : 'A' + d - 10));
    }
}
GWFN void PutColor(const GwColor *c)
{
    Hex2(c->r); Hex2(c->g); Hex2(c->b);
}
/* Attribut name="zahl" */
GWFN void AttrNum(const char *name, long v)
{
    Putc(' '); Puts(name); Puts("=\""); Num(v); Putc('"');
}
GWFN int Open(const char *name, int store)
{
    if (gw->err) return 0;
    if (!GwHostOpen(name, store)) gw->err = GW_EWRITE;
    return !gw->err;
}
GWFN void Close(void)
{
    Flush();
    if (!GwHostClose() && !gw->err) gw->err = GW_EWRITE;
}

/* --- Zeichensatz --- */

GWFN void Utf8(gwWord u)
{
    if (u < 0x80) Putc((char)u);
    else if (u < 0x800) {
        Putc((char)(0xC0 | (u >> 6)));
        Putc((char)(0x80 | (u & 0x3F)));
    } else {
        Putc((char)(0xE0 | (u >> 12)));
        Putc((char)(0x80 | ((u >> 6) & 0x3F)));
        Putc((char)(0x80 | (u & 0x3F)));
    }
}
/* Ein GEOS-Zeichen fuer XML. symbol = Zeichen einer Symbolschrift:
 * Word und LibreOffice erwarten sie ab U+F000. */
GWFN void TextChar(gwByte c, int symbol)
{
    if (symbol && c > 0x20) { Utf8((gwWord)(0xF000 | c)); return; }
    switch (c) {
    case '&': Puts("&amp;"); return;
    case '<': Puts("&lt;"); return;
    case '>': Puts("&gt;"); return;
    case '"': Puts("&quot;"); return;
    case 0x1b: Utf8(0x2009); return;    /* C_THINSPACE */
    case 0x1c: Utf8(0x2002); return;    /* C_ENSPACE */
    case 0x1d: Utf8(0x2003); return;    /* C_EMSPACE */
    case 0x1e: Utf8(0x2011); return;    /* C_NONBRKHYPHEN */
    case 0x1f: Utf8(0x00AD); return;    /* C_OPTHYPHEN */
    }
    if (c < 0x20 || c == 0x7f) return;  /* Steuerzeichen: nicht in XML */
    Utf8(c < 0x80 ? c : GwUni[c - 0x80]);
}
/* Text mit XML-Maskierung (Schriftnamen, feste Texte) */
GWFN void Esc(const char *s)
{
    while (*s) TextChar((gwByte)*s++, 0);
}

/* --- Formate --- */

GWFN void LoadChar(gwWord token)
{
    if (gw->chTok == token) return;
    GwHostChar(token, &gw->ch);
    gw->chTok = token;
}

/* Zeichenvorlage suchen, im ersten Durchgang auch anlegen. Ist die
 * Tabelle voll, gilt die erste Vorlage: Der Text bleibt vollstaendig,
 * nur sein Aussehen nicht. */
GWFN unsigned CharIndex(gwWord token)
{
    unsigned i;
    for (i = 0; i < gw->charCount; i++)
        if (gw->chars[i] == token) return i;
    if (gw->collect && i < GW_MAX_CHARS) {
        gw->chars[i] = token;
        gw->charCount++;
        return i;
    }
    return 0;
}
/* ebenso fuer Absatzvorlagen; voll: gleiche ohne Zeichenformat */
GWFN unsigned ComboIndex(gwWord pa, gwWord ch, int brk)
{
    unsigned i;
    for (i = 0; i < gw->comboCount; i++)
        if (gw->combo[i].pa == pa && gw->combo[i].ch == ch &&
            gw->combo[i].brk == (gwByte)brk) return i;
    if (gw->collect && i < GW_MAX_COMBO) {
        gw->combo[i].pa = pa;
        gw->combo[i].ch = ch;
        gw->combo[i].brk = (gwByte)brk;
        gw->comboCount++;
        return i;
    }
    for (i = 0; i < gw->comboCount; i++)
        if (gw->combo[i].pa == pa && gw->combo[i].brk == (gwByte)brk) return i;
    return 0;
}

GWFN void Walk(int part);

#ifdef GW_SHAPES
/* Bild eines freien Objekts anmelden; 0 = Tabelle voll */
GWFN int ShImage(const GwShape *s)
{
    if (gw->imageCount >= GW_MAX_IMAGES) return 0;
    gw->images[gw->imageCount++] = s->gr;
    return 1;
}
/* Text eines Rahmens mitten in einem Absatz durchlaufen und danach
 * weitermachen, als waere nichts gewesen */
GWFN void Nested(int part)
{
    int p = gw->part, inP = gw->inPara, inR = gw->inRun;
    gwWord rc = gw->runCh;
    void *pos = GwHostPush();
    Walk(part);
    GwHostPop(pos);
    gw->part = p; gw->inPara = inP; gw->inRun = inR; gw->runCh = rc;
    gw->lastSpace = 1; gw->spaces = 0;
}
#endif

/* --- Ausgabeformat: stellt die Be...-Funktionen bereit --- */
#ifdef GW_ODT
#include "gwodt.c"
#else
#include "gwdocx.c"
#ifdef GW_SHAPES
#include "shpdocx.c"
#endif
#endif

/* --- Durchlauf --- */

GWFN void ParaStart(gwWord pa, gwWord ch, int brk)
{
    unsigned i = ComboIndex(pa, ch, brk);
    gw->inPara = 1;
    if (!gw->collect) BeParaStart(i, pa, ch, brk);
}
#ifdef GW_SHAPES
/* Freie Objekte ausgeben, deren Anker bei oder vor Textstelle pos
 * liegt. Gruppen bleiben zusammen. */
GWFN void Shapes(int part, unsigned long pos)
{
    unsigned *next = &gw->shape[part == GW_BODY];
    const GwShape *s, *t;
    if (part != GW_BODY && part != GW_HEADER) return;
    while ((s = GwHostShape(part, *next)) != 0 && !gw->err) {
        unsigned n = *next + 1;
        if (s->anchor > pos) return;
        while (s->group && (t = GwHostShape(part, n)) != 0 && t->group == s->group) n++;
        if (!gw->collect) BeShapes(part, *next, n);
        else for (; *next < n; ++*next) {
            t = GwHostShape(part, *next);
            if (t->kind == GWS_TEXT) Nested(t->text);
        }
        *next = n;
    }
}
#define SHAPES(part, pos) Shapes(part, pos)
#else
#define SHAPES(part, pos)
#endif
GWFN void RunEnd(void)
{
    if (gw->inRun && !gw->collect) BeRunEnd();
    gw->inRun = 0;
}
GWFN void RunStart(gwWord ch)
{
    unsigned i;
    if (gw->inRun && gw->runCh == ch) return;
    RunEnd();
    i = CharIndex(ch);
    gw->inRun = 1;
    gw->runCh = ch;
    if (!gw->collect) { LoadChar(ch); BeRunStart(i); }
}
GWFN void ParaEnd(void)
{
    RunEnd();
    if (gw->inPara && !gw->collect) BeParaEnd();
    gw->inPara = 0;
}

/* Bild oder Feld. Ein Bild bekommt seine Nummer erst im zweiten
 * Durchgang; sie bestimmt spaeter den Dateinamen im ZIP. */
GWFN void Graphic(gwWord token, gwWord ch)
{
    if (token == GW_NONE) return;
    GwHostGraphic(token, &gw->gr);
    if (gw->gr.kind == GWG_NOTHING) return;
    if (gw->gr.kind == GWG_IMAGE) {
        if (gw->imageCount >= GW_MAX_IMAGES && !gw->collect) return;
        RunStart(ch);
        if (gw->collect) return;
        gw->images[gw->imageCount++] = token;
        if (!gw->gr.w) gw->gr.w = 1;
        if (!gw->gr.h) gw->gr.h = 1;
        BeImage(gw->imageCount);
        return;
    }
    RunStart(ch);
    if (gw->collect) return;
    if (gw->gr.kind == GWG_TEXT) {
        const char *s = gw->gr.text;
        while (*s) BeChar((gwByte)*s++);
    } else BeField(ch);
}

/* Einen Teil des Dokuments durchlaufen.
 * Umbruchzeichen beenden in GEOS die Zeile. Hier beenden sie den
 * Absatz und werden zum Umbruch vor dem naechsten. Folgt ein Umbruch
 * gleich auf einen Absatzwechsel, entsteht dadurch kein leerer Absatz. */
GWFN void Walk(int part)
{
    GwRun r;
    int brk = part == GW_BODY ? BRK_FIRST : BRK_TOP, any = 0;
    gwWord pa = GW_NONE, ch = GW_NONE;
    gw->part = part;
    gw->inPara = gw->inRun = 0;
#ifdef GW_SHAPES
    if (part == GW_BODY || part == GW_HEADER) gw->shape[part == GW_BODY] = 0;
#endif
    GwHostRewind(part);
    while (!gw->err && GwHostNext(&r)) {
        const char *p = r.text;
        unsigned n = r.len;
        pa = r.pa;
        ch = r.ch;
        for (; n; n--, p++) {
            gwByte c = (gwByte)*p;
            if (c == 0 || c == 0x19) continue;     /* Ende, Nullbreite */
            if (c == 0x0b || c == 0x0c) {          /* Abschnitt, Spalte */
                /* zwei Umbrueche hintereinander oder einer ganz vorn:
                 * dazwischen liegt eine Seite mit leerem Absatz */
                if (!gw->inPara && (brk || !any)) {
                    ParaStart(pa, ch, brk);
                    SHAPES(part, GwHostPos() + (unsigned long)(p - r.text));
                }
                ParaEnd();
                brk = c == 0x0b ? BRK_PAGE : BRK_COL;
                any = 1;
                continue;
            }
            if (!gw->inPara) {
                ParaStart(pa, ch, brk); brk = BRK_NONE; any = 1;
                SHAPES(part, GwHostPos() + (unsigned long)(p - r.text));
            }
            if (c == '\r') { ParaEnd(); continue; }
            if (c == 0x1a) { Graphic(r.gr, ch); continue; }
            RunStart(ch);
            if (gw->collect) continue;
            if (c == '\t') BeTab();
            else if (c == '\n') BeLineBreak();
            else BeChar(c);
        }
    }
    /* Word und ODT verlangen mindestens einen Absatz je Teil; ein
     * Umbruch am Textende braucht ebenfalls einen. */
    if (!gw->inPara && (brk || !any)) {
        ParaStart(pa, ch, brk);
        SHAPES(part, 0xffffffffUL);
    }
#ifdef GW_SHAPES
    if (!gw->inPara && (part == GW_BODY || part == GW_HEADER) &&
        GwHostShape(part, gw->shape[part == GW_BODY])) {
        ParaStart(pa, ch, BRK_NONE);
        SHAPES(part, 0xffffffffUL);
    }
#endif
    ParaEnd();
}

GWFN int Export(const GwPage *page)
{
    int rc;
    unsigned i;
    gw = (GwState *)GwHostAlloc(sizeof(GwState));
    if (!gw) return GW_EMEM;
    gw->page = *page;
    if (!gw->page.cols) gw->page.cols = 1;
    gw->chTok = GW_NONE;
    gw->collect = 1;
    if (page->hasHeader) Walk(GW_HEADER);
    if (page->hasFooter) Walk(GW_FOOTER);
    Walk(GW_BODY);
    gw->collect = 0;
    BeDocument();
    /* Bilder: fehlt eins, kommt ein leerer Punkt an seine Stelle,
     * damit der Verweis im Text gueltig bleibt. */
    for (i = 0; i < gw->imageCount && !gw->err; i++) {
        char name[32];
        BeImageName(name, i + 1);
        if (!Open(name, 1)) break;
        if (!GwHostImage(gw->images[i])) {
            GWCONST dot[] =
                "\211PNG\r\n\032\n\0\0\0\rIHDR\0\0\0\001\0\0\0\001\010\004\0\0\0"
                "\265\034\014\002\0\0\0\013IDATx\332cd\370\017\0\001\005\001\001"
                "\047\030\343f\0\0\0\0IEND\256B`\202";
            unsigned k;
            for (k = 0; k < sizeof(dot) - 1; k++) Putc(dot[k]);
        }
        Close();
    }
    rc = gw->err;
    GwHostFree(gw);
    gw = 0;
    return rc;
}

#ifdef GW_ODT
int GwExportOdt(const GwPage *page) { return Export(page); }
#else
int GwExportDocx(const GwPage *page) { return Export(page); }
#endif
