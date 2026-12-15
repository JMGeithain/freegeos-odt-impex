name odt.lib

longname "ODT Translator"
tokenchars "TLTX"
# TODO vor Upstream: freie Token-ID pruefen (RTF=16431, DOCX=16481)
tokenid 16482

type library, single

entry LibraryEntry

library	geos
library ui
library impex
library text
library ansic
library minizip

export TransGetImportUI
export TransGetExportUI
export TransInitImportUI
export TransInitExportUI
export TransGetImportOptions
export TransGetExportOptions
export TransImport
export TransExport
export TransGetFormat
