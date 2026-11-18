	.include	"hw.inc"
	.text
	.globl	_MissionSelectIcons
	.globl	current_icon
	.globl	_DrawIconFrame
	.globl	_InitMapDisplay
	.globl	_QueueSprite
	.globl	_UploadMapIcons
	.globl	_UploadTerritoryIcon
	.globl	territory_icon
; _MissionSelectIcons (00B868): C: MissionSelectIcons(): the strategy menu's 7 icons. Works out which
; screens can be chosen (not the current one; 7 needs a squad, 2 and 6 an available mission:
; MissionAvailable(_map_sel)), moves _strategy_sel with up/down, and draws the column frame (overlay
; lines), the current screen's icon (piece 0x6C4), the selected icon's highlight (overlay glyphs from
; ROM 0x2B65C) and the unavailable icons blanked (icon_blank_glyph).
_MissionSelectIcons:
	movem.l	d3-d7/a2-a6,-(a7)
	tst.b	_strategy_sel.w
	bne.s	L_00B880
	move.b	_cur_screen.w,_strategy_sel.w
	bne.s	L_00B880
	move.b	#0x1,_strategy_sel.w
L_00B880:
	move.w	_map_sel.l,-(a7)
	jsr	_MissionAvailable
	addq.w	#0x2,a7
	move.b	_strategy_sel.w,d1
	cmp.b	_cur_screen.w,d1
	bne.s	L_00B8A4
	subq.b	#0x1,d1
	bne.s	L_00B8A0
	tst.b	d0
	beq.s	L_00B8A4
L_00B8A0:
	addq.b	#0x1,_strategy_sel.w
L_00B8A4:
	move.w	#0xfe,d7
	move.b	_cur_screen.w,d1
	bclr	d1,d7
	tst.b	_squad_size.l
	bne.s	L_00B8BA
	andi.w	#0xff7f,d7
L_00B8BA:
	tst.b	d0
	bne.s	L_00B8C2
	andi.w	#0xff7b,d7
L_00B8C2:
	tst.b	_menu_focus.l
	bne.s	L_00B8D8
	move.b	_strategy_sel.w,d0
	btst	d0,d7
	bne.s	L_00B8D8
	move.b	#0x1,_strategy_sel.w
L_00B8D8:
	btst	#0x7,d7
	sne.b	_can_start.l
	move.w	_pad_dir.w,d0
	bpl.s	L_00B8EE
	clr.b	_pad_lock.w
	bra.s	L_00B926
L_00B8EE:
	tst.b	_menu_focus.l
	bne.s	L_00B926
	tst.b	_pad_lock.w
	bne.s	L_00B926
	tst.l	_abort_flag.w
	bne.s	L_00B926
	tst.w	d0
	beq.s	L_00B90E
	subq.w	#0x4,d0
	bne.s	L_00B926
	moveq	#0x1,d1
	bra.s	L_00B910
L_00B90E:
	moveq	#-1,d1
L_00B910:
	st.b	_pad_lock.w
	move.b	_strategy_sel.w,d0
L_00B918:
	add.b	d1,d0
	andi.w	#0x7,d0
	btst	d0,d7
	beq.s	L_00B918
	move.b	d0,_strategy_sel.w
L_00B926:
	tst.b	_menu_focus.l
	bne.s	L_00B976
	move.w	#0x8,-(a7)
	move.w	#0x1e,-(a7)
	move.w	#0x19,-(a7)
	move.w	#0x1e,-(a7)
	move.w	#0x2,-(a7)
	bsr.w	_DrawLine
	move.w	#0x19,(a7)
	move.w	#0xad,0x2(a7)
	bsr.w	_DrawLine
	move.w	#0x2,0x4(a7)
	move.w	#0xad,0x6(a7)
	bsr.w	_DrawLine
	move.w	#0x2,(a7)
	move.w	#0x1e,0x2(a7)
	bsr.w	_DrawLine
	adda.w	#0xa,a7
L_00B976:
	move.w	#0x84,d0
	move.w	#0x9b,d1
	moveq	#0x1,d5
	moveq	#0x6,d6
L_00B982:
	move.w	#0x2002,d2
	cmp.b	_cur_screen.w,d5
	beq.s	current_icon
	cmp.b	_strategy_sel.w,d5
	beq.w	L_00BA06
	btst	d5,d7
	bne.w	L_00BA48
	movem.w	d0-d1/d5-d6,-(a7)
	subi.w	#0x79,d1
	move.w	#0x2,-(a7)
	move.w	d1,-(a7)
L_00B9A8:
	moveq	#0x6,d0
	move.w	(a7),d1
	lea	icon_blank_glyph(pc),a0
	moveq	#0x8,d6
	bsr.w	overlay_glyph
	moveq	#0xe,d0
	move.w	(a7),d1
	lea	icon_blank_glyph(pc),a0
	moveq	#0x8,d6
	bsr.w	overlay_glyph
	addq.w	#0x7,(a7)
	subq.w	#0x1,0x2(a7)
	bne.s	L_00B9A8
	addq.w	#0x4,a7
	movem.w	(a7)+,d0-d1/d5-d6
	bra.w	L_00BA48
; icon_blank_glyph (00B9D6): 8x8 glyph of colour 15.
icon_blank_glyph:
	.byte	0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
	.byte	0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
; current_icon (00B9F6): Sprite of the current screen's icon (tile 0x2002 + 9 per icon).
current_icon:
	moveq	#0x9,d3
	mulu.w	d5,d3
	add.w	d3,d2
	lea	0x6c4.w,a0
	bsr.w	queue_sprite_hw
	bra.s	L_00BA48
L_00BA06:
	tst.b	_menu_focus.l
	bne.s	L_00BA48
	movem.w	d0-d1/d5-d6,-(a7)
	lea	0x2b65c.l,a0
	moveq	#0x18,d6
	subi.w	#0x80,d0
	subi.w	#0x80,d1
	movem.w	d0-d1,-(a7)
	bsr.w	overlay_glyph
	moveq	#0x8,d0
	add.w	(a7),d0
	move.w	0x2(a7),d1
	bsr.w	overlay_glyph
	moveq	#0x10,d0
	add.w	(a7),d0
	move.w	0x2(a7),d1
	addq.w	#0x4,a7
	bsr.w	overlay_glyph
	movem.w	(a7)+,d0-d1/d5-d6
L_00BA48:
	addi.w	#0x14,d1
	addq.w	#0x1,d5
	dbra	d6,L_00B982
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _DrawIconFrame (00BA58): C: DrawIconFrame(x, y, w, h): a frame of overlay lines top and bottom, with
; sides of sprites (piece 0x6A8, tile 0xA04E) or, when x is 0xFA, of lines.
_DrawIconFrame:
	movem.l	d3-d7/a2-a6,-(a7)
	subq.w	#0x1,0x30(a7)
	subq.w	#0x1,0x32(a7)
	cmpi.w	#0xfa,0x2c(a7)
	bne.s	L_00BA96
	movem.w	0x2c(a7),d0-d1/d4-d5
	move.w	d5,d3
	add.w	d1,d3
	move.w	d0,d2
	add.w	d0,d4
	move.w	#0x8,-(a7)
	movem.w	d0-d3,-(a7)
	bsr.w	_DrawLine
	move.w	d4,(a7)
	move.w	d4,0x4(a7)
	bsr.w	_DrawLine
	adda.w	#0xa,a7
	bra.s	L_00BAF2
L_00BA96:
	move.w	#0xa04e,d2
	lea	0x6a8.w,a0
	movem.w	0x2c(a7),d0-d1
	addi.w	#0x80,d0
	addi.w	#0x80,d1
	move.w	0x30(a7),d5
	move.w	0x32(a7),d3
	addq.w	#0x1,d3
	moveq	#0x1f,d4
	and.w	d3,d4
	beq.s	L_00BAD6
	move.w	d1,-(a7)
	add.w	d3,d1
	subi.w	#0x20,d1
	bsr.w	queue_sprite_hw
	subq.w	#0x4,a0
	add.w	d5,d0
	bsr.w	queue_sprite_hw
	subq.w	#0x4,a0
	sub.w	d5,d0
	move.w	(a7)+,d1
L_00BAD6:
	lsr.w	#0x5,d3
	moveq	#0x20,d4
	bra.s	L_00BAEE
L_00BADC:
	bsr.w	queue_sprite_hw
	subq.w	#0x4,a0
	add.w	d5,d0
	bsr.w	queue_sprite_hw
	subq.w	#0x4,a0
	sub.w	d5,d0
	add.w	d4,d1
L_00BAEE:
	dbra	d3,L_00BADC
L_00BAF2:
	movem.w	0x2c(a7),d0-d2/d5
	addq.w	#0x1,d0
	subq.w	#0x2,d2
	add.w	d0,d2
	move.w	d1,d3
	add.w	d1,d5
	move.w	#0x8,-(a7)
	movem.w	d0-d3,-(a7)
	bsr.w	_DrawLine
	move.w	d5,0x2(a7)
	move.w	d5,0x6(a7)
	bsr.w	_DrawLine
	adda.w	#0xa,a7
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _InitMapDisplay (00BB24): C: InitMapDisplay(): the world map screen: palettes ROM 0x1C1F8C, menu
; tiles, the map (tiles ROM 0x1C200C, map ROM 0x1C3F18) into _tile_buf2 with band palettes, font 0x13,
; VRAM for the territory icons (ROM 0x1C456C, _screen_tile_base), icon colours reset (_map_icon_state),
; an overlay of 0xC8 tiles in _grid.
_InitMapDisplay:
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x0,d0
	bsr.w	init_screen
	lea	0x1c1f8c.l,a0
	lea	_pal_src.w,a1
	moveq	#0x20,d0
	moveq	#0x3,d1
L_00BB3C:
	move.l	a0,(a1)+
	adda.w	d0,a0
	dbra	d1,L_00BB3C
	lea	0x1c07d0.l,a1
	move.w	#0x2,d0
	bsr.w	unpack_tiles_at
	move.w	#0x54,d0
	bsr.w	vram_alloc
	lea	_tile_buf2.l,a0
	lea	0x1c200c.l,a1
	lea	0x1c3f18.l,a2
	bsr.w	unpack_tiles_map
	bsr.w	set_band_palettes
	moveq	#0x13,d0
	bsr.w	load_font
	lea	0x1c456c.l,a0
	adda.w	0x62(a0),a0
	move.w	-0x2(a0),d0
	lsr.w	#0x3,d0
	add.w	0x6(a0),d0
	bsr.w	vram_alloc
	move.w	d0,_screen_tile_base.l
	lea	_map_icon_state.l,a0
	moveq	#-1,d0
	moveq	#0x31,d1
	moveq	#0x31,d0
L_00BBA4:
	move.b	d0,(a0)+
	dbra	d1,L_00BBA4
	move.w	#0xc8,d0
	bsr.w	vram_alloc
	ori.w	#0xa000,d0
	lea	_grid.l,a0
	move.w	#0x2800,d1
	bsr.w	overlay_setup
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _QueueSprite (00BBCA): C: QueueSprite(x, y): the map cursor (piece 0x6B0, tile 0x8052).
_QueueSprite:
	movem.w	0x4(a7),d0-d1
	move.w	#0x8052,d2
	lea	0x6b0.w,a0
	bra.w	queue_sprite
; _UploadMapIcons (00BBDC): C: UploadMapIcons(): every territory's icon in its colour from _terr_colors
; (a negative colour is taken as positive and the icon recoloured).
_UploadMapIcons:
	movem.l	d3-d7/a2-a6,-(a7)
	lea	_terr_colors.l,a6
	moveq	#0x31,d7
	moveq	#0x0,d3
	moveq	#0x0,d4
L_00BBEC:
	moveq	#0x31,d0
	sub.w	d7,d0
	move.b	(a6)+,d1
	bpl.s	L_00BBFC
	neg.b	d1
	move.b	d1,-0x1(a6)
	moveq	#0x0,d1
L_00BBFC:
	bsr.w	territory_icon
	dbra	d7,L_00BBEC
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _UploadTerritoryIcon (00BC0A): C: UploadTerritoryIcon(n): icon of territory n at its map position
; (_terr_map: x, y, icon).
_UploadTerritoryIcon:
	move.w	0x4(a7),d0
	movem.l	d3-d7/a2-a6,-(a7)
	lea	_terr_map,a0
	moveq	#0x10,d2
	mulu.w	d0,d2
	adda.w	d2,a0
	move.b	0xe(a0),d0
	move.w	#0x11b,d3
	move.w	#0x8e,d4
	sub.w	(a0),d3
	sub.w	0x2(a0),d4
	lea	_terr_colors.l,a0
	move.b	0(a0,d0.w),d1
	bpl.s	L_00BC3E
	neg.b	d1
L_00BC3E:
	bsr.s	territory_icon
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; territory_icon (00BC46): Icon d0 in colour d1 (0 or less: none): when its colour changed, expand its
; 1-bit tiles (ROM 0x1C456C) into VRAM in that colour; then its sprites at offset d3, d4.
territory_icon:
	ext.w	d1
	ble.w	L_00BD0A
	lea	_map_icon_state.l,a0
	cmp.b	0(a0,d0.w),d1
	beq.s	L_00BCC0
	movem.w	d3-d4,-(a7)
	move.b	d1,0(a0,d0.w)
	lea	0x1c456c.l,a0
	movea.l	a0,a1
	adda.w	0x64(a0),a1
	add.w	d0,d0
	adda.w	0(a0,d0.w),a0
	moveq	#0x0,d0
	move.w	0x6(a0),d0
	move.w	d0,d2
	lsl.w	#0x3,d2
	adda.w	d2,a1
	add.w	_screen_tile_base.l,d0
	lsl.l	#0x7,d0
	lsr.w	#0x2,d0
	ori.w	#0x4000,d0
	swap	d0
	move.w	-0x2(a0),d4
	move.w	d1,d5
	lea	0xc00004.l,a2
	move.w	#0x8f02,(a2)
	move.l	d0,(a2)
	subq.w	#0x4,a2
	subq.w	#0x1,d4
L_00BCA4:
	moveq	#0x7,d2
	move.b	(a1)+,d3
L_00BCA8:
	lsl.l	#0x4,d0
	add.b	d3,d3
	bcc.s	L_00BCB0
	or.b	d5,d0
L_00BCB0:
	dbra	d2,L_00BCA8
	move.l	d0,(a2)
	dbra	d4,L_00BCA4
	movem.w	(a7)+,d3-d4
	bra.s	L_00BCCC
L_00BCC0:
	lea	0x1c456c.l,a0
	add.w	d0,d0
	adda.w	0(a0,d0.w),a0
L_00BCCC:
	add.w	d1,d1
	move.w	#0x0,d2
	add.w	_screen_tile_base.l,d2
	move.w	(a0)+,d0
	move.w	(a0)+,d1
	add.w	d3,d0
	add.w	d4,d1
	subq.w	#0x1,d0
	cmpi.w	#0x64,d0
	bcs.s	L_00BCEA
	subq.w	#0x6,d0
L_00BCEA:
	addq.w	#0x3,d0
	addq.w	#0x1,d1
	bsr.w	queue_sprite
	add.w	(a0)+,d0
	bmi.s	L_00BD0A
L_00BCF6:
	add.w	(a0)+,d1
	andi.w	#0x6000,d2
	add.w	_screen_tile_base.l,d2
	bsr.w	queue_sprite_hw
	add.w	(a0)+,d0
	bpl.s	L_00BCF6
L_00BD0A:
	rts
	.long	_snd_state		; read by the sound driver (snd_jump_table - 4)
