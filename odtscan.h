/* ODT-Import fuer GeoWrite (FreeGEOS) - Scanner-Kern.
 * Portables C (auch auf dem Host testbar), keine GEOS-Abhaengigkeiten.
 * Lizenz: Apache 2.0 (wie FreeGEOS). */
#ifndef ODTSCAN_H
#define ODTSCAN_H

/* Ausrichtung */
#define ODT_JUST_LEFT    0
#define ODT_JUST_CENTER  1
#define ODT_JUST_RIGHT   2
#define ODT_JUST_FULL    3

typedef struct {
    int bold, italic, underline;
    int sizeHalfPoints;      /* 0 = Standard */
} OdtCharAttr;

typedef struct {
    int justification;       /* ODT_JUST_* */
    int headingLevel;        /* 0 = normal, 1..6 */
    int listLevel;           /* -1 = keine Liste, sonst 0.. */
    int inTableCell;
} OdtParaAttr;

/* Direkte Host-Funktionen statt Funktionszeigern:
 * Funktionszeiger-Aufrufe haengen in GOC (verifiziert 15.12.2026). */
int OdtHostReadByte(void);
void OdtHostParaBegin(const OdtParaAttr *para);
void OdtHostTextRun(const char *geosText, const OdtCharAttr *attr);
void OdtHostParaEnd(void);

/* Stiltabelle leeren (vor styles.xml). */
void OdtScanReset(void);
/* styles.xml stromweise lesen und benannte Stile sammeln.
 * Rueckgabe 0 = ok (auch wenn Datei fehlt, entscheidet Aufrufer). */
int OdtScanStyles(void);
/* content.xml stromweise scannen (Automatikstile werden mitgelesen).
 * Rueckgabe 0 = ok, 1 = kein office:document-content gefunden. */
int OdtScanDocument(void);

/* Ein Unicode-Codepoint -> GEOS-Byte (0 = weglassen). */
unsigned char OdtUnicodeToGeos(unsigned long cp);

#endif
