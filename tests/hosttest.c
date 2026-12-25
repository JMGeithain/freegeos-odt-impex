/* Host-Test: liest .odt (ZIP via zlib, Rolle von MiniZip auf GEOS),
 * prueft Dateierkennung und faehrt den Scanner-Kern. Ausgabe strukturiert
 * fuer tests/run_tests.py. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../odtscan.h"

static unsigned char *fileData; static long fileLen;

static int findEntry(const char *name, long *off, long *compSize, int *method)
{
    long i; int nl = strlen(name);
    for (i = fileLen - 22; i >= 0; i--) {
        if (!memcmp(fileData + i, "PK\x05\x06", 4)) {
            long cd = fileData[i+16] | fileData[i+17]<<8 |
                      (long)fileData[i+18]<<16 | (long)fileData[i+19]<<24;
            long p = cd;
            while (p + 46 <= fileLen && !memcmp(fileData + p, "PK\x01\x02", 4)) {
                int fnl = fileData[p+28] | fileData[p+29]<<8;
                int efl = fileData[p+30] | fileData[p+31]<<8;
                int cml = fileData[p+32] | fileData[p+33]<<8;
                if (fnl == nl && !memcmp(fileData + p + 46, name, nl)) {
                    *method = fileData[p+10] | fileData[p+11]<<8;
                    *compSize = fileData[p+20] | fileData[p+21]<<8 |
                                (long)fileData[p+22]<<16 | (long)fileData[p+23]<<24;
                    *off = fileData[p+42] | fileData[p+43]<<8 |
                           (long)fileData[p+44]<<16 | (long)fileData[p+45]<<24;
                    return 1;
                }
                p += 46 + fnl + efl + cml;
            }
            return 0;
        }
    }
    return 0;
}

typedef struct { z_stream zs; int method, done; unsigned char in[4096];
                 long remain, pos; unsigned char out[4096]; int outPos, outLen; } ZipReader;
static ZipReader zr;

static int openEntry(const char *name)
{
    long off, comp; int method;
    if (!findEntry(name, &off, &comp, &method)) return 0;
    { int fnl = fileData[off+26] | fileData[off+27]<<8;
      int efl = fileData[off+28] | fileData[off+29]<<8;
      zr.pos = off + 30 + fnl + efl; }
    zr.remain = comp; zr.method = method; zr.done = 0;
    zr.outPos = zr.outLen = 0;
    if (method == 8) {
        memset(&zr.zs, 0, sizeof(zr.zs));
        if (inflateInit2(&zr.zs, -15) != Z_OK) return 0;
    }
    return 1;
}
static void closeEntry(void) { if (zr.method == 8) inflateEnd(&zr.zs); }

int OdtHostReadByte(void)
{
    if (zr.outPos < zr.outLen) return zr.out[zr.outPos++];
    if (zr.done) return -1;
    if (zr.method == 0) {                    /* stored */
        long chunk = zr.remain > 4096 ? 4096 : zr.remain;
        if (chunk <= 0) { zr.done = 1; return -1; }
        memcpy(zr.out, fileData + zr.pos, chunk);
        zr.pos += chunk; zr.remain -= chunk;
        zr.outLen = chunk; zr.outPos = 0;
        return zr.out[zr.outPos++];
    }
    zr.zs.next_out = zr.out; zr.zs.avail_out = sizeof(zr.out);
    while (zr.zs.avail_out == sizeof(zr.out)) {
        if (zr.zs.avail_in == 0) {
            long chunk = zr.remain > 4096 ? 4096 : zr.remain;
            if (chunk <= 0) { zr.done = 1; return -1; }
            memcpy(zr.in, fileData + zr.pos, chunk);
            zr.pos += chunk; zr.remain -= chunk;
            zr.zs.next_in = zr.in; zr.zs.avail_in = chunk;
        }
        if (inflate(&zr.zs, Z_NO_FLUSH) == Z_STREAM_END) zr.done = 1;
    }
    zr.outLen = sizeof(zr.out) - zr.zs.avail_out; zr.outPos = 0;
    if (zr.outLen == 0) return -1;
    return zr.out[zr.outPos++];
}

void OdtHostParaBegin(const OdtParaAttr *p)
{
    int i;
    printf("PARA just=%d head=%d list=%d tbl=%d hdr=%d label=[",
           p->justification, p->headingLevel, p->listLevel,
           p->inTableCell, p->tableHeader);
    { const unsigned char *q = (const unsigned char *)p->listLabel;
      for (; *q; q++) { if (*q >= 0x20 && *q < 0x7F) putchar(*q); else printf("<%02X>", *q); } }
    printf("]");
    if (p->listLabel[0] && p->color.state == ODT_COLOR_RGB)
        printf(" col=%02X%02X%02X", p->color.red, p->color.green, p->color.blue);
    printf(" tabs=%d", p->nTabStops);
    for (i = 0; i < p->nTabStops; i++) printf(" %d", p->tabStops[i]);
    printf("\n");
}
void OdtHostImageRef(const char *href, int w, int h)
{ printf("IMGREF %s %dx%d\n", href, w, h); }
void OdtHostImage(int w, int h)
{ printf("IMAGE %dx%d\n", w, h); }
void OdtHostTextRun(const char *t, const OdtCharAttr *a)
{
    const unsigned char *p = (const unsigned char *)t;
    printf("RUN b=%d i=%d u=%d sz=%d", a->bold, a->italic, a->underline, a->sizeHalfPoints);
    if (a->color.state == ODT_COLOR_RGB)   /* Farbe nur, wenn gesetzt */
        printf(" col=%02X%02X%02X", a->color.red, a->color.green, a->color.blue);
    printf(" [");
    for (; *p; p++) { if (*p >= 0x20 && *p < 0x7F) putchar(*p); else printf("<%02X>", *p); }
    printf("]\n");
}
void OdtHostParaEnd(void) { printf("END\n"); }

int main(int argc, char **argv)
{
    FILE *f; int rc, c; char mime[64]; int n = 0;
    if (argc < 2) return 2;
    f = fopen(argv[1], "rb"); if (!f) { printf("ERROR open\n"); return 1; }
    fseek(f, 0, SEEK_END); fileLen = ftell(f); fseek(f, 0, SEEK_SET);
    fileData = malloc(fileLen ? fileLen : 1);
    if (fread(fileData, 1, fileLen, f) != (size_t)fileLen) return 1;
    fclose(f);
    if (fileLen < 4 || memcmp(fileData, "PK\x03\x04", 4)) { printf("ERROR not-zip\n"); return 1; }
    if (!openEntry("mimetype")) { printf("ERROR no-mimetype\n"); return 1; }
    while ((c = OdtHostReadByte()) >= 0 && n < 63) mime[n++] = c;
    mime[n] = 0; closeEntry();
    if (strncmp(mime, "application/vnd.oasis.opendocument.text", 39)) {
        printf("ERROR wrong-mimetype %s\n", mime); return 1;
    }
    OdtScanReset();
    if (openEntry("styles.xml")) { OdtScanStyles(); closeEntry(); }
    if (!openEntry("content.xml")) { printf("ERROR no-content-xml\n"); return 1; }
    OdtScanImages(); closeEntry();          /* Vorscan wie im Translator */
    if (!openEntry("content.xml")) { printf("ERROR no-content-xml\n"); return 1; }
    rc = OdtScanDocument();
    closeEntry();
    printf("RC=%d\n", rc);
    return rc;
}
