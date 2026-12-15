/* ODT-Import fuer GeoWrite (FreeGEOS) - Streaming-Scanner fuer
 * content.xml (und styles.xml fuer benannte Stile).
 * Kein XML-Parser noetig: Tags werden einzeln gelesen, unbekannte
 * uebersprungen. Speicherbedarf konstant (Stiltabelle fest).
 * Lizenz: Apache 2.0. */
#include <string.h>
#include "odtscan.h"

/* Prototypen (GOC braucht sie vor Verwendung) */
typedef struct Scanner Scanner;
int nextByte(Scanner *s);
void ungetByte(Scanner *s, int c);
void flushText(Scanner *s);
void emitGeos(Scanner *s, unsigned char g);
void emitUtf8(Scanner *s, int first);
void emitEntity(Scanner *s);
int attrGet(const char *tag, const char *name, char *out, int outSize);
void handleTag(Scanner *s, char *tag, int stylesOnly);
int scanXml(int stylesOnly);

/* ---------- Zeichensatz: Unicode -> GEOS, Tabelle wie DOCX-Import
 * (Werte nach charset.goc des RTF-Translators) ---------- */
unsigned char OdtUnicodeToGeos(unsigned long cp)
{
    /* Werte aus Ansi1252ToGeos des RTF-Translators (charset.goc) */
    static const struct { unsigned short cp; unsigned char geos; } tab[] = {
        {0x00A0,0xCA},{0x00A1,0xC1},{0x00A2,0xA2},{0x00A3,0xA3},
        {0x00A4,0xDB},{0x00A5,0xB4},{0x00A6,0x7C},{0x00A7,0xA4},
        {0x00A8,0xFD},{0x00A9,0xA9},{0x00AA,0xBB},{0x00AB,0xC7},
        {0x00AC,0xC2},{0x00AD,0x1F},{0x00AE,0xA8},{0x00AF,0xF8},
        {0x00B0,0xA1},{0x00B1,0xB1},{0x00B4,0xAB},{0x00B5,0xB5},
        {0x00B6,0xA6},{0x00B7,0xE1},{0x00B8,0xFC},{0x00BA,0xBC},
        {0x00BB,0xC8},{0x00BF,0xC0},{0x00C0,0xCB},{0x00C1,0xE7},
        {0x00C2,0xE5},{0x00C3,0xCC},{0x00C4,0x80},{0x00C5,0x81},
        {0x00C6,0xAE},{0x00C7,0x82},{0x00C8,0xE9},{0x00C9,0x83},
        {0x00CA,0xE6},{0x00CB,0xE8},{0x00CC,0xED},{0x00CD,0xEA},
        {0x00CE,0xEB},{0x00CF,0xEC},{0x00D1,0x84},{0x00D2,0xF1},
        {0x00D3,0xEE},{0x00D4,0xEF},{0x00D5,0xCD},{0x00D6,0x85},
        {0x00D7,0x78},{0x00D8,0xAF},{0x00D9,0xF4},{0x00DA,0xF2},
        {0x00DB,0xF3},{0x00DC,0x86},{0x00DD,0xDF},{0x00DF,0xA7},
        {0x00E0,0x88},{0x00E1,0x87},{0x00E2,0x89},{0x00E3,0x8B},
        {0x00E4,0x8A},{0x00E5,0x8C},{0x00E6,0xBE},{0x00E7,0x8D},
        {0x00E8,0x8F},{0x00E9,0x8E},{0x00EA,0x90},{0x00EB,0x91},
        {0x00EC,0x93},{0x00ED,0x92},{0x00EE,0x94},{0x00EF,0x95},
        {0x00F1,0x96},{0x00F2,0x98},{0x00F3,0x97},{0x00F4,0x99},
        {0x00F5,0x9B},{0x00F6,0x9A},{0x00F7,0xD6},{0x00F8,0xBF},
        {0x00F9,0x9D},{0x00FA,0x9C},{0x00FB,0x9E},{0x00FC,0x9F},
        {0x00FD,0xDE},{0x00FF,0xD8},{0x0152,0xCE},{0x0153,0xCF},
        {0x0178,0xD9},{0x0192,0xC4},{0x02C6,0xF6},{0x02DC,0xF7},
        {0x2013,0xD0},{0x2014,0xD1},{0x2018,0xD4},{0x2019,0xD5},
        {0x201A,0xE2},{0x201C,0xD2},{0x201D,0xD3},{0x201E,0xE3},
        {0x2020,0xA0},{0x2021,0xE0},{0x2022,0xA5},{0x2026,0xC9},
        {0x2030,0xE4},{0x2039,0xDC},{0x203A,0xDD},{0x2122,0xAA},
    };
    unsigned i;
    if (cp >= 0x20 && cp < 0x7F) return (unsigned char)cp;
    if (cp == '\t' || cp == '\n' || cp == '\r') return (unsigned char)cp;
    for (i = 0; i < sizeof(tab)/sizeof(tab[0]); i++)
        if (tab[i].cp == cp) return tab[i].geos;
    if (cp == 0) return 0;
    return '?';
}


/* ---------- Stiltabelle ---------- */
#define MAX_STYLES 160
typedef struct {
    char name[40];
    char parent[40];
    int hasBold, bold, hasItalic, italic, hasUnder, under;
    int sizeHalfPoints;      /* 0 = nicht gesetzt */
    int hasJust, justification;
} OdtStyle;
static OdtStyle styles[MAX_STYLES];
static int nStyles;

void OdtScanReset(void) { nStyles = 0; }

OdtStyle *findStyle(const char *name)
{
    int i;
    for (i = 0; i < nStyles; i++)
        if (!strcmp(styles[i].name, name)) return &styles[i];
    return 0;
}

/* Stil (mit Elternkette) auf Absatz-/Zeichenattribute anwenden. */
void applyStyle(const char *name, OdtParaAttr *para, OdtCharAttr *ch, int depth)
{
    OdtStyle *st;
    if (!name || !name[0] || depth > 6) return;
    st = findStyle(name);
    if (!st) return;
    if (st->parent[0]) applyStyle(st->parent, para, ch, depth + 1);
    if (st->hasBold)   ch->bold = st->bold;
    if (st->hasItalic) ch->italic = st->italic;
    if (st->hasUnder)  ch->underline = st->under;
    if (st->sizeHalfPoints) ch->sizeHalfPoints = st->sizeHalfPoints;
    if (para && st->hasJust) para->justification = st->justification;
}


/* Ueberschriften-Ebene aus Stilname/Elternkette (LibreOffice schreibt
 * HTML-h1 als text:p mit Heading-Stil statt text:h). 0 = keine. */
int styleHeadingLevel(const char *name, int depth)
{
    OdtStyle *st; const char *p; int lvl;
    if (!name || !name[0] || depth > 6) return 0;
    p = strstr(name, "Heading");
    if (!p) p = strstr(name, "berschrift");
    if (p) {
        char last = name[strlen(name) - 1];
        lvl = (last >= '1' && last <= '6') ? last - '0' : 1;
        return lvl;
    }
    st = findStyle(name);
    return st ? styleHeadingLevel(st->parent, depth + 1) : 0;
}

/* ---------- Scanner ---------- */
struct Scanner {
    int pushback;            /* -2 = leer */
    OdtParaAttr para;
    OdtCharAttr baseChar;    /* aus Absatzstil */
    OdtCharAttr spanStack[8];
    int spanDepth;
    int inPara, paraHasText, sawDocument;
    int listDepth, pendingList;   /* naechster Absatz ist Listenpunkt */
    int tableDepth, skipDepth;
    int curStyle;            /* Index in styles[], -1 = keiner */
    char textBuf[256]; int textLen;
};

int nextByte(Scanner *s)
{
    if (s->pushback != -2) { int c = s->pushback; s->pushback = -2; return c; }
    return OdtHostReadByte();
}
void ungetByte(Scanner *s, int c) { s->pushback = c; }

OdtCharAttr *curChar(Scanner *s)
{
    return s->spanDepth > 0 ? &s->spanStack[s->spanDepth - 1] : &s->baseChar;
}

void flushText(Scanner *s)
{
    if (s->textLen > 0) {
        s->textBuf[s->textLen] = 0;
        OdtHostTextRun(s->textBuf, curChar(s));
        s->textLen = 0;
        s->paraHasText = 1;
    }
}
void emitGeos(Scanner *s, unsigned char g)
{
    if (g == 0) return;
    if (s->textLen >= (int)sizeof(s->textBuf) - 2) flushText(s);
    s->textBuf[s->textLen++] = (char)g;
}

void emitUtf8(Scanner *s, int first)
{
    unsigned long cp; int extra, i, c;
    if (first < 0x80) { emitGeos(s, OdtUnicodeToGeos(first)); return; }
    if ((first & 0xE0) == 0xC0) { cp = first & 0x1F; extra = 1; }
    else if ((first & 0xF0) == 0xE0) { cp = first & 0x0F; extra = 2; }
    else if ((first & 0xF8) == 0xF0) { cp = first & 0x07; extra = 3; }
    else { emitGeos(s, '?'); return; }
    for (i = 0; i < extra; i++) {
        c = nextByte(s);
        if (c < 0 || (c & 0xC0) != 0x80) { emitGeos(s, '?'); if (c >= 0) ungetByte(s, c); return; }
        cp = (cp << 6) | (c & 0x3F);
    }
    emitGeos(s, OdtUnicodeToGeos(cp));
}

void emitEntity(Scanner *s)
{
    char name[16]; int n = 0, c;
    while ((c = nextByte(s)) >= 0 && c != ';' && n < 15) name[n++] = (char)c;
    name[n] = 0;
    if (!strcmp(name, "amp")) emitGeos(s, '&');
    else if (!strcmp(name, "lt")) emitGeos(s, '<');
    else if (!strcmp(name, "gt")) emitGeos(s, '>');
    else if (!strcmp(name, "quot")) emitGeos(s, '"');
    else if (!strcmp(name, "apos")) emitGeos(s, '\'');
    else if (name[0] == '#') {
        unsigned long cp = 0; const char *p = name + 1; int hex = (*p == 'x' || *p == 'X');
        if (hex) p++;
        for (; *p; p++) {
            cp = cp * (hex ? 16 : 10) +
                 (*p >= '0' && *p <= '9' ? *p - '0' :
                  *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 :
                  *p >= 'A' && *p <= 'F' ? *p - 'A' + 10 : 0);
        }
        emitGeos(s, OdtUnicodeToGeos(cp));
    } else emitGeos(s, '?');
}

/* Attribut name="wert" aus Tag-Inhalt holen (Name mit Praefix). */
int attrGet(const char *tag, const char *name, char *out, int outSize)
{
    int nl = strlen(name); const char *p = tag; int n = 0;
    while ((p = strstr(p, name)) != 0) {
        if ((p == tag || p[-1] == ' ') && p[nl] == '=' && p[nl + 1] == '"') {
            p += nl + 2;
            while (*p && *p != '"' && n < outSize - 1) out[n++] = *p++;
            out[n] = 0;
            return 1;
        }
        p += nl;
    }
    return 0;
}
int attrInt(const char *tag, const char *name, int dflt)
{
    char buf[16]; int v = 0, i, any = 0;
    if (!attrGet(tag, name, buf, sizeof(buf))) return dflt;
    for (i = 0; buf[i]; i++)
        if (buf[i] >= '0' && buf[i] <= '9') { v = v * 10 + buf[i] - '0'; any = 1; }
    return any ? v : dflt;
}
/* Schriftgroesse "16pt"/"0.56cm"/"12" -> halbe Punkte. */
int parseSize(const char *v)
{
    long whole = 0, frac = 0, fdiv = 1; const char *p = v;
    while (*p >= '0' && *p <= '9') whole = whole * 10 + (*p++ - '0');
    if (*p == '.') { p++; while (*p >= '0' && *p <= '9' && fdiv < 1000) { frac = frac * 10 + (*p++ - '0'); fdiv *= 10; } }
    /* Wert in Tausendstel der Einheit */
    whole = whole * 1000 + frac * 1000 / fdiv;
    if (!strcmp(p, "cm")) whole = whole * 2835 / 100;        /* 1cm=28.35pt */
    else if (!strcmp(p, "mm")) whole = whole * 2835 / 1000;
    else if (!strcmp(p, "in")) whole = whole * 72;
    else if (!strcmp(p, "%")) whole = whole * 12 / 100;      /* von 12pt */
    /* sonst pt (oder ohne Einheit) */
    return (int)(whole * 2 / 1000);
}

/* Eigenschaften eines style:style einsammeln. */
void styleProps(Scanner *s, const char *name, char *tag)
{
    OdtStyle *st; char val[64];
    if (s->curStyle < 0) return;
    st = &styles[s->curStyle];
    if (!strcmp(name, "style:paragraph-properties")) {
        if (attrGet(tag, "fo:text-align", val, sizeof(val))) {
            st->hasJust = 1;
            st->justification = !strcmp(val, "center") ? ODT_JUST_CENTER :
                (!strcmp(val, "end") || !strcmp(val, "right")) ? ODT_JUST_RIGHT :
                !strcmp(val, "justify") ? ODT_JUST_FULL : ODT_JUST_LEFT;
        }
    } else if (!strcmp(name, "style:text-properties")) {
        if (attrGet(tag, "fo:font-weight", val, sizeof(val))) {
            st->hasBold = 1;
            st->bold = !strcmp(val, "bold") ||
                (val[0] >= '6' && val[0] <= '9' && val[1] == '0' && val[2] == '0');
        }
        if (attrGet(tag, "fo:font-style", val, sizeof(val))) {
            st->hasItalic = 1;
            st->italic = !strcmp(val, "italic") || !strcmp(val, "oblique");
        }
        if (attrGet(tag, "style:text-underline-style", val, sizeof(val)) ||
            attrGet(tag, "style:text-underline-type", val, sizeof(val))) {
            st->hasUnder = 1;
            st->under = strcmp(val, "none") != 0;
        }
        if (attrGet(tag, "fo:font-size", val, sizeof(val)))
            st->sizeHalfPoints = parseSize(val);
    }
}

void beginPara(Scanner *s, char *tag, int heading)
{
    char val[64];
    memset(&s->para, 0, sizeof(s->para));
    memset(&s->baseChar, 0, sizeof(s->baseChar));
    s->spanDepth = 0;
    s->para.listLevel = -1;
    s->para.inTableCell = s->tableDepth > 0;
    if (heading) {
        int lvl = attrInt(tag, "text:outline-level", 1);
        s->para.headingLevel = lvl < 1 ? 1 : lvl > 6 ? 6 : lvl;
    }
    if (attrGet(tag, "text:style-name", val, sizeof(val))) {
        applyStyle(val, &s->para, &s->baseChar, 0);
        if (!s->para.headingLevel)
            s->para.headingLevel = styleHeadingLevel(val, 0);
    }
    if (s->pendingList) {
        s->para.listLevel = s->listDepth > 0 ? s->listDepth - 1 : 0;
        s->pendingList = 0;
    }
    s->inPara = 1; s->paraHasText = 0;
    OdtHostParaBegin(&s->para);
}

void handleTag(Scanner *s, char *tag, int stylesOnly)
{
    int endTag = (tag[0] == '/');
    char *name = tag + (endTag ? 1 : 0);
    char nameBuf[48]; int ni = 0;
    char val[64];
    while (name[ni] && name[ni] != ' ' && name[ni] != '/' && ni < 47) {
        nameBuf[ni] = name[ni]; ni++;
    }
    nameBuf[ni] = 0; name = nameBuf;

    /* --- Stile (styles.xml und Automatikstile in content.xml) --- */
    if (!strcmp(name, "style:style")) {
        if (!endTag) {
            s->curStyle = -1;
            if (attrGet(tag, "style:name", val, sizeof(val)) && val[0]) {
                OdtStyle *old = findStyle(val);
                if (old) { memset(old, 0, sizeof(*old)); strcpy(old->name, val); s->curStyle = old - styles; }
                else if (nStyles < MAX_STYLES) {
                    memset(&styles[nStyles], 0, sizeof(OdtStyle));
                    strncpy(styles[nStyles].name, val, 39);
                    s->curStyle = nStyles++;
                }
                if (s->curStyle >= 0 &&
                    attrGet(tag, "style:parent-style-name", val, sizeof(val)))
                    strncpy(styles[s->curStyle].parent, val, 39);
            }
        } else s->curStyle = -1;
        return;
    }
    if (s->curStyle >= 0 && !endTag) { styleProps(s, name, tag); return; }
    if (stylesOnly) return;

    /* --- Dokument --- */
    if (!endTag && (!strcmp(name, "office:document-content") ||
                    !strcmp(name, "office:document")))
        s->sawDocument = 1;
    else if (!strcmp(name, "office:annotation") ||
             !strcmp(name, "text:tracked-changes") ||
             !strcmp(name, "office:scripts") ||
             !strcmp(name, "draw:frame")) {
        if (!endTag) s->skipDepth++;
        else if (s->skipDepth) s->skipDepth--;
    }
    else if (s->skipDepth > 0) { /* Inhalt ueberspringen */ }
    else if (!strcmp(name, "table:table")) {
        if (!endTag) s->tableDepth++; else if (s->tableDepth) s->tableDepth--;
    }
    else if (!strcmp(name, "text:list")) {
        if (!endTag) s->listDepth++; else if (s->listDepth) s->listDepth--;
    }
    else if (!endTag && !strcmp(name, "text:list-item")) s->pendingList = 1;
    else if (!endTag && !strcmp(name, "text:p")) beginPara(s, tag, 0);
    else if (!endTag && !strcmp(name, "text:h")) beginPara(s, tag, 1);
    else if (endTag && (!strcmp(name, "text:p") || !strcmp(name, "text:h"))) {
        flushText(s);
        if (s->inPara) {
            if (!s->paraHasText) {           /* Leerzeile erhalten */
                emitGeos(s, ' '); flushText(s);
            }
            OdtHostParaEnd();
        }
        s->inPara = 0; s->spanDepth = 0;
    }
    else if (!strcmp(name, "text:span") || !strcmp(name, "text:a")) {
        flushText(s);
        if (!endTag) {
            if (s->spanDepth < 8) {
                s->spanStack[s->spanDepth] = *curChar(s);
                s->spanDepth++;
                if (attrGet(tag, "text:style-name", val, sizeof(val)))
                    applyStyle(val, 0, curChar(s), 0);
            }
        } else if (s->spanDepth > 0) s->spanDepth--;
    }
    else if (!endTag && s->inPara && !strcmp(name, "text:tab")) emitGeos(s, '\t');
    else if (!endTag && s->inPara && !strcmp(name, "text:line-break")) emitGeos(s, '\n');
    else if (!endTag && s->inPara && !strcmp(name, "text:s")) {
        int n = attrInt(tag, "text:c", 1), i;
        if (n > 64) n = 64;
        for (i = 0; i < n; i++) emitGeos(s, ' ');
    }
    /* alles andere: ignorieren */
}

int scanXml(int stylesOnly)
{
    static Scanner s; int c; /* static: GEOS-Stack ist klein */
    memset(&s, 0, sizeof(s));
    s.pushback = -2;
    s.para.listLevel = -1;
    s.curStyle = -1;

    while ((c = nextByte(&s)) >= 0) {
        if (c == '<') {
            static char tag[1024]; int n = 0; int quote = 0;
            while ((c = nextByte(&s)) >= 0) {
                if (c == '"') quote = !quote;
                if (c == '>' && !quote) break;
                if (n < (int)sizeof(tag) - 1) tag[n++] = (char)c;
            }
            if (c < 0) break;
            tag[n] = 0;
            if (tag[0] == '?' || tag[0] == '!') continue;
            if (n > 0 && tag[n - 1] == '/') {
                /* leeres Element: Start- und End-Tag melden */
                tag[n - 1] = 0;
                flushText(&s);
                handleTag(&s, tag, stylesOnly);
                { static char endTag[1030]; endTag[0] = '/';
                  strncpy(endTag + 1, tag, sizeof(endTag) - 2);
                  handleTag(&s, endTag, stylesOnly); }
            } else {
                flushText(&s);
                handleTag(&s, tag, stylesOnly);
            }
        } else if (s.inPara && !s.skipDepth && s.curStyle < 0) {
            if (c == '&') emitEntity(&s);
            else if (c == '\r' || c == '\n') { /* XML-Whitespace im Absatz */ }
            else emitUtf8(&s, c);
        }
    }
    flushText(&s);
    return stylesOnly ? 0 : (s.sawDocument ? 0 : 1);
}

int OdtScanStyles(void) { return scanXml(1); }
int OdtScanDocument(void) { return scanXml(0); }
