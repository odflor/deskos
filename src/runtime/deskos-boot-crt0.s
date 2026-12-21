.include "c128.inc"
.include "zeropage.inc"

.export __STARTUP__ : absolute = 1
.import zerobss, initlib, _main, _boot_load_shell, _boot_status

.segment "LOADADDR"
        .word $B380

.segment "STARTUP"
        jmp start
        ; Kernel delegates the first shell load to the splash loader.
        jmp _boot_load_shell
        jmp _boot_status

start:
        sei
        cld
        ldx #$FF
        txs
        lda #MMU_CFG_CC65
        sta MMU_CR
        lda #0
        sta c_sp
        sta FNAM_BANK
        lda #$C0
        sta c_sp+1
        cli
        jsr zerobss
        jsr initlib
        jmp _main
