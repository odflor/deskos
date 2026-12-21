.include "c128.inc"
.include "cbm_kernal.inc"

.export _deskos_native128, _deskos_native128_size

; Copied over the abandoned kernel. This area stays visible when BASIC ROM
; is enabled and is outside the RAM used by the native cold-start routines.
NATIVE_LINE = $0B00
BASIC_EXECUTE = $AFA5

.rodata
_deskos_native128:
        sei
        cld
        ldx #$ff
        txs
        lda #0
        sta MMU_CR
        sta $D030              ; Restore the native 1 MHz clock.

        ; Apply the same MMU defaults and high-RAM support code as RESET.
        ldx #10
mmu_defaults:
        lda $E04B,x
        sta $D500,x
        dex
        bpl mmu_defaults
        lda #0
        sta INIT_STATUS
        jsr $E0CD
        jsr IOINIT
        jsr RAMTAS
        jsr RESTOR
        jsr CINT

        ; BASIC 7 cold start through the banner, followed by direct execution
        ; of a BASIC line in place of PHOENIX's disk autoboot.
        jsr $417A
        jsr $4251
        jsr $4045
        jsr $419B
        lda INIT_STATUS
        ora #1
        sta INIT_STATUS
        ldx #3
        stx $0A00              ; BASIC warm-start vector at $4003.
        ldx #$fb
        txs
        lda #$ff
        sta $3C                ; No BASIC line number in direct mode.
        cli
        ldx #<(NATIVE_LINE - 1)
        ldy #>(NATIVE_LINE - 1)
        jmp BASIC_EXECUTE
_deskos_native128_size = * - _deskos_native128
