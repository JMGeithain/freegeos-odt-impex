/* gwodt.c - Ausgabe als OpenDocument-Text (ODT, ISO/IEC 26300).
 * Lizenz: Apache 2.0. Wird von gwexp.c eingebunden.
 *
 * Leseanleitung:
 * Ein ODT ist ein ZIP mit diesen Teilen:
 *   mimetype               muss als erstes und ungepackt darin stehen
 *   styles.xml             Seitenformat, Kopf- und Fusszeile
 *   content.xml            der Text
 *   Pictures/imageN.png    die Bilder
 *   META-INF/manifest.xml  Verzeichnis aller Teile
 * ODT kennt keine Formate direkt am Text, nur Vorlagen. Darum stehen
 * vor dem Text "automatische Vorlagen": T0, T1 ... fuer Zeichen und
 * P0, P1 ... fuer Absaetze (die Nummern aus CharIndex/ComboIndex).
 * styles.xml und content.xml brauchen sie jeweils selbst.
 * Alle Masse werden in Punkt geschrieben.
 */

GWCONST odtNs[] =
    " xmlns:office=\"urn:oasis:names:tc:opendocument:xmlns:office:1.0\""
    " xmlns:style=\"urn:oasis:names:tc:opendocument:xmlns:style:1.0\""
    " xmlns:text=\"urn:oasis:names:tc:opendocument:xmlns:text:1.0\""
    " xmlns:draw=\"urn:oasis:names:tc:opendocument:xmlns:drawing:1.0\""
    " xmlns:number=\"urn:oasis:names:tc:opendocument:xmlns:datastyle:1.0\""
    " xmlns:fo=\"urn:oasis:names:tc:opendocument:xmlns:xsl-fo-compatible:1.0\""
    " xmlns:svg=\"urn:oasis:names:tc:opendocument:xmlns:svg-compatible:1.0\""
    " xmlns:xlink=\"http://www.w3.org/1999/xlink\" office:version=\"1.2\">";
GWCONST xmlHead[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";

GWFN void BeImageName(char *out, unsigned n)
{
    GWCONST base[] = "Pictures/image";
    int i;
    for (i = 0; base[i]; i++) out[i] = base[i];
    if (n > 99) out[i++] = (char)('0' + n / 100);
    if (n > 9)  out[i++] = (char)('0' + n / 10 % 10);
    out[i++] = (char)('0' + n % 10);
    out[i++] = '.'; out[i++] = 'p'; out[i++] = 'n'; out[i++] = 'g';
    out[i] = 0;
}

/* Attribut mit einem Mass; v in 1/8 Punkt, geschrieben als "12.375pt" */
GWFN void AttrPt(const char *name, long v)
{
    int r;
    Putc(' '); Puts(name); Puts("=\"");
    if (v < 0) { Putc('-'); v = -v; }
    Num(v / 8);
    r = (int)(v % 8) * 125;
    if (r) { Putc('.'); Putc((char)('0' + r / 100));
             Putc((char)('0' + r / 10 % 10)); Putc((char)('0' + r % 10)); }
    Puts("pt\"");
}
GWFN void AttrColor(const char *name, const GwColor *c)
{
    Putc(' '); Puts(name); Puts("=\"#"); PutColor(c); Putc('"');
}

#ifdef GW_SHAPES
#include "shpodt.c"
#endif

/* Zeichenformat gw->ch als style:text-properties. inPara = in einer
 * Absatzvorlage: nur Schrift und Groesse, denn alles Weitere wuerde
 * sich auf jeden Text im Absatz vererben. */
GWFN void TextProps(int inPara)
{
    const GwChar *c = &gw->ch;
    /* fo:font-family will Namen mit Leerzeichen in Hochkommas */
    Puts("<style:text-properties fo:font-family=\"'"); Esc(c->font); Puts("'\"");
    if (c->family == 4) Puts(" style:font-charset=\"x-symbol\"");
    AttrPt("fo:font-size", c->halfPoints * 4L);
    if (inPara) { Puts("/>"); return; }
    AttrColor("fo:color", &c->color);
    if (c->flags & GWC_BOLD)      Puts(" fo:font-weight=\"bold\"");
    if (c->flags & GWC_ITALIC)    Puts(" fo:font-style=\"italic\"");
    if (c->flags & GWC_UNDERLINE)
        Puts(" style:text-underline-style=\"solid\" style:text-underline-width=\"auto\""
             " style:text-underline-color=\"font-color\"");
    if (c->flags & GWC_STRIKE)    Puts(" style:text-line-through-style=\"solid\"");
    if (c->flags & GWC_OUTLINE)   Puts(" style:text-outline=\"true\"");
    if (c->flags & GWC_ALLCAP)    Puts(" fo:text-transform=\"uppercase\"");
    if (c->flags & GWC_SMALLCAP)  Puts(" fo:font-variant=\"small-caps\"");
    if (c->flags & GWC_HIDDEN)    Puts(" text:display=\"none\"");
    if (c->flags & GWC_SUPER)     Puts(" style:text-position=\"super 58%\"");
    else if (c->flags & GWC_SUB)  Puts(" style:text-position=\"sub 58%\"");
    if (c->flags & GWC_BOXED)     Puts(" fo:border=\"0.5pt solid #000000\"");
    if (c->flags & GWC_BG)        AttrColor("fo:background-color", &c->bg);
    if (c->width && c->width != 100) {
        Puts(" style:text-scale=\""); Num(c->width); Puts("%\"");
    }
    if (c->spacing) {             /* 1/20 Punkt */
        int s = c->spacing;
        Puts(" fo:letter-spacing=\"");
        if (s < 0) { Putc('-'); s = -s; }
        Num(s / 20); Putc('.'); Putc((char)('0' + s % 20 / 2));
        Puts(s % 2 ? "5pt\"" : "pt\"");
    }
    Puts("/>");
}

GWFN void Border(int bit, const char *name)
{
    const GwPara *p = &gw->pa;
    int w = p->borderWidth < 2 ? 2 : p->borderWidth;
    if (!(p->border & bit)) return;
    if (p->border & GWB_DOUBLE) w *= 3;     /* zwei Linien und Luecke */
    Putc(' '); Puts(name); Puts("=\"");
    Num(w / 8); Putc('.'); Putc((char)('0' + w % 8 * 10 / 8));
    Puts(p->border & GWB_DOUBLE ? "pt double #" : "pt solid #");
    PutColor(&p->borderColor); Putc('"');
}

/* Absatzvorlage P<i> */
GWFN void ParaStyle(unsigned i)
{
    GwPara *p = &gw->pa;
    int brk = gw->combo[i].brk, first = brk == BRK_FIRST, k;
    GwHostPara(gw->combo[i].pa, p);
    if (brk) p->top = 0;
    if (brk >= BRK_FIRST) brk = BRK_NONE;
    Puts("<style:style style:name=\"P"); Num(i);
    if (first && gw->page.titlePage) Puts("\" style:master-page-name=\"Erste");
    Puts("\" style:family=\"paragraph\"><style:paragraph-properties");
    AttrPt("fo:margin-left", p->left);
    AttrPt("fo:margin-right", p->right);
    AttrPt("fo:text-indent", (long)p->first - p->left);
    AttrPt("fo:margin-top", p->top);
    AttrPt("fo:margin-bottom", p->bottom);
    if (p->leading) AttrPt("fo:line-height", p->leading);
    else { Puts(" fo:line-height=\""); Num((p->lineSpacing * 100L + 128) / 256); Puts("%\""); }
    Puts(" fo:text-align=\"");
    Puts(p->just == 1 ? "end" : p->just == 2 ? "center" :
         p->just == 3 ? "justify" : "start");
    Puts("\"");
    if (p->flags & GWP_KEEPNEXT) Puts(" fo:keep-with-next=\"always\"");
    if (p->flags & GWP_KEEPTOG)  Puts(" fo:keep-together=\"always\"");
    if (!brk && (p->flags & GWP_COLBREAK)) brk = BRK_COL;
    if (brk == BRK_COL && gw->page.cols < 2) brk = BRK_PAGE;
    if (brk) Puts(brk == BRK_PAGE ? " fo:break-before=\"page\""
                                  : " fo:break-before=\"column\"");
    if (p->border & 0x0f) {
        Border(GWB_LEFT, "fo:border-left");
        Border(GWB_RIGHT, "fo:border-right");
        Border(GWB_TOP, "fo:border-top");
        Border(GWB_BOTTOM, "fo:border-bottom");
        AttrPt("fo:padding", p->borderSpace);
        Puts(p->border & GWB_INNER ? " style:join-border=\"false\""
                                   : " style:join-border=\"true\"");
    }
    if (p->flags & GWP_BG) AttrColor("fo:background-color", &p->bg);
    Putc('>');
    if (p->tabCount) {
        /* ODT zaehlt Tabstopps ab dem Absatzeinzug, GEOS ab dem Rand */
        Puts("<style:tab-stops>");
        for (k = 0; k < p->tabCount; k++) {
            const GwTab *t = &p->tabs[k];
            Puts("<style:tab-stop");
            AttrPt("style:position", (long)t->pos - p->left);
            if (t->type == 1) Puts(" style:type=\"center\"");
            if (t->type == 2) Puts(" style:type=\"right\"");
            if (t->type == 3) {
                Puts(" style:type=\"char\" style:char=\"");
                TextChar((gwByte)(t->anchor > ' ' ? t->anchor : ','), 0); Putc('"');
            }
            if (t->leader)
                Puts(t->leader == 2 ?
                    " style:leader-style=\"solid\" style:leader-text=\"_\"" :
                    " style:leader-style=\"dotted\" style:leader-text=\".\"");
            Puts("/>");
        }
        Puts("</style:tab-stops>");
    }
    Puts("</style:paragraph-properties>");
    LoadChar(gw->combo[i].ch);
    TextProps(1);
    Puts("</style:style>");
}

/* Datumsteil: Name eines number:...-Elements, bei lng die lange Form */
GWFN void DatePart(const char *name, int lng)
{
    Puts("<number:"); Puts(name);
    if (lng) Puts(" number:style=\"long\"");
    Puts("/>");
}
GWFN void DateText(const char *s)
{
    Puts("<number:text>"); Puts(s); Puts("</number:text>");
}
/* Datumsvorlagen D0 bis D20, Nummern wie DateTimeFormat */
GWFN void DateStyles(void)
{
    int f;
    for (f = 0; f <= 20; f++) {
        int time = f >= 15;
        Puts(time ? "<number:time-style style:name=\"D"
                  : "<number:date-style style:name=\"D");
        Num(f); Puts("\">");
        if (f <= 1 || f == 6) { DatePart("day-of-week", 1); DateText(", "); }
        if (f <= 3 || f == 6 || f == 7) { DatePart("day", 0); DateText(". "); }
        if (f <= 3 || f == 6 || f == 7 || f == 9 || f == 12)
            Puts("<number:month number:style=\"long\" number:textual=\"true\"/>");
        if (f <= 3 || f == 9) { DateText(" "); DatePart("year", 1); }
        if (f == 4 || f == 5 || f == 8) {
            DatePart("day", 1); DateText("."); DatePart("month", 1); DateText(".");
            if (f != 8) DatePart("year", 1);
        }
        if (f == 10) { DatePart("month", 1); DateText("."); DatePart("year", 1); }
        if (f == 11) DatePart("year", 1);
        if (f == 13) DatePart("day", 0);
        if (f == 14) DatePart("day-of-week", 1);
        if (time) {
            if (f != 18) DatePart("hours", 1);
            if (f != 18 && f != 17) DateText(":");
            if (f != 17) DatePart("minutes", 1);
            if (f == 15 || f == 18 || f == 19) { DateText(":"); DatePart("seconds", 1); }
        }
        Puts(time ? "</number:time-style>" : "</number:date-style>");
    }
}

/* automatische Vorlagen fuer Text; Vorlagen, die der jeweilige Teil
 * nicht benutzt, stoeren nicht */
GWFN void AutoStyles(void)
{
    unsigned i;
    for (i = 0; i < gw->comboCount && !gw->err; i++) ParaStyle(i);
    for (i = 0; i < gw->charCount && !gw->err; i++) {
        Puts("<style:style style:name=\"T"); Num(i);
        Puts("\" style:family=\"text\">");
        LoadChar(gw->chars[i]);
        TextProps(0);
        Puts("</style:style>");
    }
    DateStyles();
}

GWFN void BeParaStart(unsigned index, gwWord pa, gwWord ch, int brk)
{
    (void)pa; (void)ch; (void)brk;
    Puts("<text:p text:style-name=\"P"); Num(index); Puts("\">");
    gw->lastSpace = 1;          /* fuehrende Leerzeichen zaehlen sonst nicht */
    gw->spaces = 0;
}
/* Mehrere Leerzeichen fasst ODT zu einem zusammen; ab dem zweiten
 * stehen sie als text:s mit Anzahl. */
GWFN void Spaces(void)
{
    if (gw->spaces) {
        Puts("<text:s"); AttrNum("text:c", gw->spaces); Puts("/>");
        gw->spaces = 0;
    }
}
GWFN void BeParaEnd(void) { Puts("</text:p>"); }
GWFN void BeRunStart(unsigned index)
{
    Puts("<text:span text:style-name=\"T"); Num(index); Puts("\">");
}
GWFN void BeRunEnd(void) { Spaces(); Puts("</text:span>"); }
GWFN void BeTab(void)
{
    Spaces(); Puts("<text:tab/>"); gw->lastSpace = 1;
}
GWFN void BeLineBreak(void)
{
    Spaces(); Puts("<text:line-break/>"); gw->lastSpace = 1;
}
GWFN void BeChar(gwByte c)
{
    if (c == ' ') {
        if (gw->lastSpace) gw->spaces++;
        else { Putc(' '); gw->lastSpace = 1; }
        return;
    }
    Spaces();
    gw->lastSpace = 0;
    TextChar(c, gw->ch.family == 4);
}
GWFN void BeField(gwWord ch)
{
    const char *tag = "text:page-number";
    int date = 0;
    (void)ch;
    Spaces();
    gw->lastSpace = 0;
    switch (gw->gr.field) {
    case GWF_PAGES:    tag = "text:page-count"; break;
    case GWF_SECTION:  Putc('1'); return;       /* kennt ODT nicht */
    case GWF_CREATED:  tag = "text:creation-date"; date = 1; break;
    case GWF_MODIFIED: tag = "text:modification-date"; date = 1; break;
    case GWF_NOW:      tag = "text:date"; date = 1; break;
    }
    if (date && gw->gr.format >= 15)
        tag = gw->gr.field == GWF_NOW ? "text:time" :
              gw->gr.field == GWF_CREATED ? "text:creation-time" :
                                            "text:modification-time";
    Putc('<'); Puts(tag);
    if (date) {
        Puts(" style:data-style-name=\"D");
        Num(gw->gr.format <= 20 ? gw->gr.format : 4); Putc('"');
    } else {
        if (gw->gr.field == GWF_PAGE) Puts(" text:select-page=\"current\"");
        Puts(" style:num-format=\"");
        Putc("1AaIi"[gw->gr.format <= 4 ? gw->gr.format : 0]); Putc('"');
    }
    Putc('>');
    if (!date) Putc('1');
    Puts("</"); Puts(tag); Putc('>');
}
GWFN void BeImage(unsigned n)
{
    char name[32];
    Spaces();
    gw->lastSpace = 0;
    Puts("<draw:frame draw:name=\"Bild"); Num(n);
    Puts("\" text:anchor-type=\"as-char\"");
    AttrPt("svg:width", gw->gr.w * 8L);
    AttrPt("svg:height", gw->gr.h * 8L);
    Puts("><draw:image xlink:type=\"simple\" xlink:show=\"embed\""
         " xlink:actuate=\"onLoad\" xlink:href=\"");
    BeImageName(name, n);
    Puts(name);
    Puts("\"/></draw:frame>");
}

/* Seitenformat. Ohne Kopfzeile ist der obere Rand der von GeoWrite.
 * Mit Kopfzeile teilt er sich: hoechstens 36 Punkt Papierrand, der
 * Rest ist Platz der Kopfzeile. Unten ebenso. */
GWFN void SeiteOut(void)
{
    const GwPage *g = &gw->page;
    long top = g->top, bot = g->bottom, hd = 0, ft = 0, gap = 0;
    if (g->hasHeader) {
        hd = top;
        top = g->headPos ? g->headPos : top / 2 > 288 ? 288 : top / 2;
        if (top > hd) top = hd;
        hd -= top;
    }
    if (g->hasFooter) {
        ft = bot;
        bot = bot / 2 > 288 ? 288 : bot / 2;
        if (g->footPos && g->footPos < bot) bot = g->footPos;
        ft -= bot;
        /* Platz bis zur Fusszeile; 14 Punkt bleiben fuer ihren Text */
        if (g->footPos) gap = ft + bot - g->footPos - 112;
        if (gap < 0) gap = 0;
        if (gap > ft) gap = ft;
        ft -= gap;
    }
    Puts("<style:page-layout style:name=\"Seite\"><style:page-layout-properties");
    AttrPt("fo:page-width", g->w * 8L);
    AttrPt("fo:page-height", g->h * 8L);
    Puts(g->landscape ? " style:print-orientation=\"landscape\""
                      : " style:print-orientation=\"portrait\"");
    AttrPt("fo:margin-top", top);
    AttrPt("fo:margin-bottom", bot);
    AttrPt("fo:margin-left", g->left);
    AttrPt("fo:margin-right", g->right);
    Putc('>');
    if (g->cols > 1) {
        Puts("<style:columns"); AttrNum("fo:column-count", g->cols);
        AttrPt("fo:column-gap", g->colSpace);
        Putc('>');
        if (g->rule)
            Puts("<style:column-sep style:width=\"0.5pt\" style:color=\"#000000\""
                 " style:height=\"100%\"/>");
        Puts("</style:columns>");
    }
    Puts("</style:page-layout-properties>");
    if (g->hasHeader) {
        Puts("<style:header-style><style:header-footer-properties");
        AttrPt("fo:min-height", hd);
        Puts(" fo:margin-bottom=\"0pt\"/></style:header-style>");
    }
    if (g->hasFooter) {
        Puts("<style:footer-style><style:header-footer-properties");
        AttrPt("fo:min-height", ft);
        AttrPt("fo:margin-top", gap);
        Puts("/></style:footer-style>");
    }
    Puts("</style:page-layout>");
}

GWFN void FileEntry(const char *path, const char *type)
{
    Puts("<manifest:file-entry manifest:full-path=\""); Puts(path);
    Puts("\" manifest:media-type=\""); Puts(type); Puts("\"/>");
}

/* Alle Teile ausser den Bildern schreiben */
GWFN void BeDocument(void)
{
    unsigned i;
    GWCONST mime[] = "application/vnd.oasis.opendocument.text";
    if (!Open("mimetype", 1)) return;
    Puts(mime);
    Close();
    if (!Open("styles.xml", 0)) return;
    Puts(xmlHead); Puts("<office:document-styles"); Puts(odtNs);
    Puts("<office:styles><style:default-style style:family=\"paragraph\">"
         "<style:paragraph-properties fo:widows=\"0\" fo:orphans=\"0\"");
    AttrPt("style:tab-stop-distance", gw->page.defTab ? gw->page.defTab : 288);
    Puts("/></style:default-style>"
         "<style:style style:name=\"Standard\" style:family=\"paragraph\"/>");
#ifdef GW_SHAPES
    ShDefs();
#endif
    Puts("</office:styles><office:automatic-styles>");
    SeiteOut();
#ifdef GW_SHAPES
    ShStyles(GW_HEADER);
#endif
    if (gw->page.hasHeader || gw->page.hasFooter) AutoStyles();
    Puts("</office:automatic-styles><office:master-styles>"
         "<style:master-page style:name=\"Standard\" style:page-layout-name=\"Seite\">");
    if (gw->page.hasHeader) {
        Puts("<style:header>"); Walk(GW_HEADER); Puts("</style:header>");
    }
    if (gw->page.hasFooter) {
        Puts("<style:footer>"); Walk(GW_FOOTER); Puts("</style:footer>");
    }
    Puts("</style:master-page>");
    /* erste Seite ohne Kopf- und Fusszeile, danach die normale */
    if (gw->page.titlePage)
        Puts("<style:master-page style:name=\"Erste\" style:page-layout-name=\"Seite\""
             " style:next-style-name=\"Standard\"/>");
    Puts("</office:master-styles></office:document-styles>");
    Close();
    if (!Open("content.xml", 0)) return;
    Puts(xmlHead); Puts("<office:document-content"); Puts(odtNs);
    Puts("<office:automatic-styles>");
    AutoStyles();
#ifdef GW_SHAPES
    ShStyles(GW_BODY);
#endif
    Puts("</office:automatic-styles><office:body><office:text>");
    Walk(GW_BODY);
    Puts("</office:text></office:body></office:document-content>");
    Close();
    if (!Open("META-INF/manifest.xml", 0)) return;
    Puts(xmlHead);
    Puts("<manifest:manifest xmlns:manifest="
         "\"urn:oasis:names:tc:opendocument:xmlns:manifest:1.0\""
         " manifest:version=\"1.2\">");
    FileEntry("/", mime);
    FileEntry("styles.xml", "text/xml");
    FileEntry("content.xml", "text/xml");
    for (i = 0; i < gw->imageCount; i++) {
        char name[32];
        BeImageName(name, i + 1);
        FileEntry(name, "image/png");
    }
    Puts("</manifest:manifest>");
    Close();
}
