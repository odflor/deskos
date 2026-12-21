.include "zeropage.inc"
.export __STARTUP__ : absolute = 1
.import zerobss, _main, __APP_STACK_TOP__

.segment "STARTUP"
        lda #<__APP_STACK_TOP__
        sta c_sp
        lda #>__APP_STACK_TOP__
        sta c_sp+1
        jsr zerobss
.ifdef DESKOS_APP_INITLIB
        .import initlib
        jsr initlib
.endif
        jmp _main
