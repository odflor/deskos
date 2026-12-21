.include "cbm_kernal.inc"

.export _deskos_native64, _deskos_native64_size

AUTOSTART = $8000
BOOTSTRAP = $9000
PARAM_SOURCE = $0B00
LOADER = $033C
KEYBUF = $0277
KEYCOUNT = $C6
BASIC_START = $2B
BASIC_VARS = $2D
BASIC_VECTORS = $E453
BASIC_INIT = $E3BF
BASIC_BANNER = $E422
BASIC_RELINK = $A533
BASIC_WARM = $A002
PARAM_SIZE = 20

.rodata
_deskos_native64:
bootstrap:
        .word BOOTSTRAP + (cold_start - bootstrap)
        .word BOOTSTRAP + (cold_start - bootstrap)
        .byte $C3, $C2, $CD, $38, $30

cold_start:
        sei
        lda #0
        sta AUTOSTART+4        ; This reset hook is one-shot.
        sta $D016
        jsr IOINIT
        jsr RAMTAS
        jsr RESTOR
        jsr CINT
        cli
        jsr BASIC_VECTORS
        jsr BASIC_INIT
        jsr BASIC_BANNER

        ; Loading through IEC leaves the cassette buffer available.
        ldx #0
copy_loader:
        lda BOOTSTRAP + (loader - bootstrap),x
        sta LOADER,x
        inx
        cpx #loader_end - loader
        bne copy_loader
        ldx #PARAM_SIZE - 1
copy_params:
        lda PARAM_SOURCE,x
        sta params,x
        dex
        bpl copy_params
        ldx #$fb
        txs
        jmp LOADER

loader:
        lda params+1
        ldx #<(params+4)
        ldy #>(params+4)
        jsr SETNAM
        lda #1
        ldx params
        ldy #0
        lda params+2
        ora params+3
        beq set_lfs
        iny                     ; Respect the PRG load address for machine code.
set_lfs:
        lda #1
        jsr SETLFS
        lda #0
        ldx BASIC_START
        ldy BASIC_START+1
        jsr LOAD
        bcs load_error
        lda params+2
        ora params+3
        bne machine_code

        stx BASIC_VARS
        sty BASIC_VARS+1
        jsr BASIC_RELINK
        lda #$52                ; RUN followed by Return in the keyboard buffer.
        sta KEYBUF
        lda #$55
        sta KEYBUF+1
        lda #$4E
        sta KEYBUF+2
        lda #13
        sta KEYBUF+3
        lda #4
        sta KEYCOUNT
        jmp (BASIC_WARM)

machine_code:
        lda params+2
        sta LOADER + (entry_call - loader) + 1
        lda params+3
        sta LOADER + (entry_call - loader) + 2
        cmp #$A0
        bcc entry_call
        cmp #$C0
        bcs entry_call
        lda $01                 ; Expose RAM under BASIC, leave KERNAL and I/O.
        and #$FE
        sta $01
entry_call:
        jsr $FFFF
        lda #$37
        sta $01
        jmp (BASIC_WARM)

load_error:
        lda #13
        jsr BSOUT
        ldx #0
print_error:
        lda LOADER + (load_message - loader),x
        beq ready
        jsr BSOUT
        inx
        bne print_error
ready:
        jmp (BASIC_WARM)
load_message:
        .byte "LOAD ERROR",13,0
loader_end:
params = LOADER + (loader_end - loader)
.assert params + PARAM_SIZE <= $0400, error, "C64 loader exceeds cassette buffer"
bootstrap_end:
_deskos_native64_size = bootstrap_end - bootstrap
.assert _deskos_native64_size > 128 .and _deskos_native64_size <= 256, error, "RUN64 bootstrap must fit two ABI chunks"
