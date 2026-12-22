.export _krnl_vdc_vram_kib

.bss
original_low: .res 1
original_high: .res 1
marker_readback: .res 1

.code
_krnl_vdc_vram_kib:
        php
        sei
        ldx #18
        jsr read_register
        pha
        ldx #19
        jsr read_register
        pha
        ldx #28
        jsr read_register
        pha
        ora #$10
        jsr write_register

        ; Follow examples/vdc test.prg: write $AA at $0000 and $55 at $4000.
        ldy #$00
        jsr address
        jsr read_register
        sta original_low
        ldy #$40
        jsr address
        jsr read_register
        sta original_high
        ldy #$00
        jsr address
        lda #$aa
        jsr write_register
        ldy #$40
        jsr address
        lda #$55
        jsr write_register
        ldy #$00
        jsr address
        jsr read_register
        cmp #$aa
        bne vram16

        ; Some VDC emulations remap the missing DRAM address line to A15.
        ; Repeat the BASIC test with $8000 before confirming 64 KB.
        ldy #$80
        jsr address
        jsr read_register
        pha
        ldy #$80
        jsr address
        lda #$55
        jsr write_register
        ldy #$00
        jsr address
        jsr read_register
        sta marker_readback
        ldy #$80
        jsr address
        pla
        jsr write_register
        lda marker_readback
        cmp #$aa
        bne vram16
        lda #64
        bne restore
vram16:
        lda #16
restore:
        pha
        ldy #$40
        jsr address
        lda original_high
        jsr write_register
        ldy #$00
        jsr address
        lda original_low
        jsr write_register
        pla
        tay
        pla
        ldx #28
        jsr write_register
        pla
        ldx #19
        jsr write_register
        pla
        ldx #18
        jsr write_register
        tya
        ldx #0
        plp
        rts

address:
        ldx #18
        tya
        jsr write_register
        inx
        lda #0
        jsr write_register
        ldx #31
        rts

read_register:
        jsr select_register
        lda $d601
        rts

write_register:
        jsr select_register
        sta $d601
        rts

select_register:
        stx $d600
wait:
        bit $d600
        bpl wait
        rts

; Temporary overlay for menu navigation. Capture the 80x25 text and
; attribute planes at their current VDC bases, without assuming spare VRAM.
.export _krnl_menu_save, _krnl_menu_restore
.importzp ptr1
.bss
.export _krnl_menu_planes
_krnl_menu_planes:
menu_planes: .res 4000
direction: .res 1
.code
_krnl_menu_save:
        lda #1
        bne transfer
_krnl_menu_restore:
        lda #0
transfer:
        php
        sei
        sta direction
        lda #<menu_planes
        sta ptr1
        lda #>menu_planes
        sta ptr1+1
        ldx #18
        jsr read_register
        pha
        inx
        jsr read_register
        pha
        ldx #12                 ; display base
        jsr plane
        ldx #20                 ; attribute base
        jsr plane
        pla
        ldx #19
        jsr write_register
        pla
        dex
        jsr write_register
        plp
        rts
plane:
        jsr read_register
        pha
        inx
        jsr read_register
        tay
        pla
        ldx #18
        jsr write_register
        inx
        tya
        jsr write_register
        ldx #31
        jsr select_register
        ldx #7                  ; 7 full pages and 208 bytes per plane
        ldy #0
transfer_byte:
        bit $d600
        bpl transfer_byte
        lda direction
        bne save_byte
        lda (ptr1),y
        sta $d601
        jmp advance
save_byte:
        lda $d601
        sta (ptr1),y
advance:
        iny
        beq next_page
        cpx #0
        bne transfer_byte
        cpy #208
        bne transfer_byte
        clc
        tya
        adc ptr1
        sta ptr1
        bcc plane_done
        inc ptr1+1
plane_done:
        rts
next_page:
        inc ptr1+1
        dex
        jmp transfer_byte

.export _sample_ports, _invert_cell, _ports
.bss
_ports: .res 4
cell: .res 2
.code
_sample_ports:
        php
        sei
        ; Disconnect all keyboard columns before reading the shared CIA
        ; lines. C128 cursor Down (K2, row 4) otherwise looks like Fire.
        lda $d02f
        pha
        ora #7
        sta $d02f
        lda $dc00
        pha
        lda $dc02
        pha
        lda #0
        sta $dc02
        lda $dc00
        sta _ports
        lda $dc01
        sta _ports+1
        ; Select POT inputs only after sampling the digital buttons.
        lda #$c0
        sta $dc02
        lda #$7f
        sta $dc00
        ; Allow two SID ADC periods after selecting control port 1.
        ldx #2
@wait:  ldy #220
@loop:  dey
        bne @loop
        dex
        bne @wait
        lda $d419
        sta _ports+2
        lda $d41a
        sta _ports+3
        pla
        sta $dc02
        pla
        sta $dc00
        pla
        sta $d02f
        plp
        rts

; Toggle only reverse video. Preserve the VDC update address for conio.
_invert_cell:
        php
        sei
        sta cell
        stx cell+1
        ldx #18
        jsr read_register
        pha
        inx
        jsr read_register
        pha
        ldx #21
        jsr read_register
        clc
        adc cell
        sta cell
        dex
        jsr read_register
        adc cell+1
        sta cell+1
        jsr @seek
        jsr read_register
        eor #$40
        pha
        jsr @seek
        pla
        jsr write_register
        pla
        ldx #19
        jsr write_register
        pla
        dex
        jsr write_register
        plp
        rts
@seek:  ldx #18
        lda cell+1
        jsr write_register
        inx
        lda cell
        jsr write_register
        ldx #31
        rts

; Restore only the columns and rows occupied by a desktop pull-down,
; including its highlighted title. Both planes use the same 80-cell pitch.
.export _krnl_erase_menu
.import popa
.bss
menu_width: .res 1
menu_rows:  .res 1
menu_left:  .res 1
.export _krnl_top
_krnl_top: .res 1
.code
_krnl_erase_menu:
        sta menu_rows
        jsr popa
        sta menu_width
        jsr popa
        sta menu_left
        php
        sei
        ldx #18
        jsr read_register
        pha
        inx
        jsr read_register
        pha
        lda #<menu_planes
        ldy #>menu_planes
        ldx #12
        jsr @plane
        lda #<(menu_planes+2000)
        ldy #>(menu_planes+2000)
        ldx #20
        jsr @plane
        pla
        ldx #19
        jsr write_register
        pla
        dex
        jsr write_register
        lda #0
        sta _krnl_top
        plp
        rts
@plane:
        clc
        adc menu_left
        sta ptr1
        tya
        adc #0
        sta ptr1+1
        inx
        jsr read_register
        clc
        adc menu_left
        sta cell
        dex
        jsr read_register
        adc #0
        sta cell+1
        lda menu_rows
        pha
        ldy _krnl_top
        beq @row
@skip:  jsr @advance
        dey
        bne @skip
@row:
        ldx #18
        lda cell+1
        jsr write_register
        inx
        lda cell
        jsr write_register
        ldx #31
        jsr select_register
        ldy #0
@byte:
        bit $d600
        bpl @byte
        lda (ptr1),y
        sta $d601
        iny
        cpy menu_width
        bne @byte
        jsr @advance
        dec menu_rows
        bne @row
        pla
        sta menu_rows
        rts
@advance:
        clc
        lda ptr1
        adc #80
        sta ptr1
        bcc :+
        inc ptr1+1
:       clc
        lda cell
        adc #80
        sta cell
        bcc :+
        inc cell+1
:       rts
