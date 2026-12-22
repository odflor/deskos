.import _krnl_reu_probe, _geo_probe
.import __SHELL_START__
MIN_BANKS = 8                  ; 512 KiB in 64 KiB banks

.segment "LOADADDR"
        .word __SHELL_START__
.code
        jsr _krnl_reu_probe
        ldx #1
        cmp #MIN_BANKS
        bcs done
        jsr _geo_probe
        ldx #2
        cmp #MIN_BANKS
        bcs done
        lda #0
        ldx #0
done:   rts
