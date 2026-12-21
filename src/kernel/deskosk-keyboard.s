.export _boot_bind_keys

; PFKEY takes the address of a three-byte pointer in zero page.
PFKEY = $ff65
key_pointer = $fa

.rodata
help_key: .byte $84
recall_key: .byte $86

.code
_boot_bind_keys:
        lda #<help_key
        sta key_pointer
        lda #>help_key
        sta key_pointer+1
        lda #0
        sta key_pointer+2
        lda #key_pointer
        ldx #10
        ldy #1
        jsr PFKEY
        lda #<recall_key
        sta key_pointer
        lda #>recall_key
        sta key_pointer+1
        lda #key_pointer
        ldx #3
        ldy #1
        jmp PFKEY
