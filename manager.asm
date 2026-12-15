; ODT Translator - Manager, nach Vorlage Library/Breadbox/Impex/RTF
; Lizenz: Apache 2.0
include stdapp.def
include vm.def
include impex.def
include Objects/gCtrlC.def

imptproc_TEXT   segment public 'CODE'
  extrn  IMPORTPROCEDURE: far
  extrn  GETFORMAT: far
imptproc_TEXT   ends

exptproc_TEXT   segment public 'CODE'
  extrn  EXPORTPROCEDURE: far
exptproc_TEXT   ends

global  LibraryEntry: far
global  TransExport: far
global  TransImport: far
global  TransGetFormat: far
global  TransGetImportUI: far
global  TransGetExportUI: far
global  TransInitImportUI: far
global  TransInitExportUI: far
global  TransGetImportOptions: far
global  TransGetExportOptions: far

INIT    segment resource
        assume cs:INIT
        db      "OK"
        dw      InfoResource
        dw      1                       ; ein Sub-Format
        dw      mask IDC_TEXT           ; Text-Translator
        db      "OK"

LibraryEntry proc far
        clc
        ret
LibraryEntry endp
INIT    ends

ASM     segment resource
        assume cs:ASM

TransExport proc far
        uses    es,ds,si,di
        .enter
          push    ds
          push    si
          mov     ax,idata
          mov     ds,ax
          call    EXPORTPROCEDURE
        .leave
        ret
TransExport endp

TransImport proc far
        uses    es,ds,si,di
_vmc    local   dword
        .enter
          push    ds
          push    si
          push    ss
          lea     ax,_vmc
          push    ax
          mov     ax,idata
          mov     ds,ax
          call    IMPORTPROCEDURE
          mov     bx,dx
          movdw   dxcx,_vmc
        .leave
        ret
TransImport endp

TransGetFormat proc far
        uses    es,ds,si,di,bx,dx
        .enter
          push    si
          mov     ax,idata
          mov     ds,ax
          call    GETFORMAT
          mov     cx,ax
          xor     ax,ax
        .leave
        retf
TransGetFormat endp

TransGetImportUI proc far
        xor     cx,cx
        ret
TransGetImportUI endp

TransGetExportUI proc far
        xor     cx,cx
        ret
TransGetExportUI endp

TransGetImportOptions proc far
        xor     dx,dx
        ret
TransGetImportOptions endp

TransGetExportOptions proc far
        xor     dx,dx
        ret
TransGetExportOptions endp

TransInitImportUI proc far
        ret
TransInitImportUI endp

TransInitExportUI proc far
        ret
TransInitExportUI endp

ASM     ends

InfoResource    segment lmem LMEM_TYPE_GENERAL,mask LMF_IN_RESOURCE

infoTable       dw      fmt_1_name,fmt_1_mask
                D_OPTR  0
                dw      0,0
                dw      08000h          ; nur Import (RTF: 0C000h = beides)
                dw      0               ; keine weiteren Formate

fmt_1_name      chunk   char
        char    "OpenDocument Text (ODT)",0
fmt_1_name      endc

fmt_1_mask      chunk   char
        char    "*.odt",0
fmt_1_mask      endc

InfoResource    ends
