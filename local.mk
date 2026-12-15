# ODT Translator - in den FreeGEOS-Baum unter
# Library/Breadbox/Impex/ODT einhaengen (wie DOCX/RTF daneben).
# Leseanleitung: Diese Datei wird nur im FreeGEOS-Baum gebraucht,
# wenn der Ordner als Library/Breadbox/Impex/ODT eingehaengt ist
# (siehe BUILD.md). Sie enthaelt keine eigenen Regeln, sondern
# zieht die System-Makefile-Vorlage ein, die aus odt.gp,
# manager.asm und den .goc-Dateien die Library baut.
#include <$(SYSMAKEFILE)>
# Zusaetzliche Flags fuer den GOC-Compiler: -L odt sagt ihm,
# zu welcher Library die erzeugten Objekte gehoeren (Name aus
# odt.gp). odtscan.c taucht hier nicht auf, weil imptproc.goc
# es per #include direkt einbindet und es kein eigenes Objekt
# wird.
XGOCFLAGS = -L odt
