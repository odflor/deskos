.include "zeropage.inc"
.export _krnl_picker_matches

request_style = $0F73

.code
; The picker supplies a terminated name of at most 16 characters.
; Fastcall passes the name pointer in A/X.
.proc _krnl_picker_matches
        sta ptr1
        stx ptr1+1
        lda request_style
        bpl yes
        ldy #0
find_end:
        lda (ptr1),y
        beq suffix
        iny
        bne find_end
suffix:
        tya
        sec
        sbc #4
        beq no
        bcc no
        tay
        lda (ptr1),y
        cmp #$2E               ; period
        bne no
        ldx #0
letter:
        iny
        lda (ptr1),y
        and #$5F               ; Fold the PETSCII letter variants.
        cmp extension,x
        bne no
        inx
        cpx #3
        bne letter
yes:    lda #1
        rts
no:     lda #0
        rts
extension:
        .byte $4D, $55, $53     ; MUS
.endproc
