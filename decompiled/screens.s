	.include	"hw.inc"
	.text
	.globl	pad_retarget
	.globl	main_entry
	.globl	_SetupMissionScreen
	.globl	setup_mission_screen
	.globl	_FixedSprites
	.globl	_BlankSprites
	.globl	_OverlayClear
	.globl	_OverlayMap
	.globl	_OverlayUpload
	.globl	_DrawLine
	.globl	overlay_setup
	.globl	overlay_clear
	.globl	overlay_map
	.globl	overlay_upload
	.globl	overlay_line
	.globl	line_outcode_y
	.globl	L_00A56E
	.globl	overlay_cell_tile
	.globl	overlay_glyph
	.globl	glyph_rows_0
	.globl	glyph_rows_2
	.globl	glyph_rows_4
	.globl	glyph_rows_6
	.globl	overlay_alloc_rect
	.globl	overlay_alloc_column
	.globl	setup_panel_screen
	.globl	_SetupTeamScreen
	.globl	_SetupBriefScreen
	.globl	_SetupEquipScreen
	.globl	_SetupModsScreen
	.globl	_SetupResearchScreen
	.globl	_LoadPanelGfx
	.globl	set_band_palettes
	.globl	set_cells_palette
	.globl	screen_menu
	.globl	unpack_map
	.globl	_ScreenTitle
	.globl	_ScreenTitle2
	.globl	_ScreenMenu
	.globl	_ScreenMenu2
	.globl	_FlagSprites
	.globl	_TitleSprites
	.globl	_MenuBox
	.globl	menu_box_row
	.globl	_ScreenIntro
	.globl	_IntroPalette
	.globl	_ScreenBriefA
	.globl	_ScreenBriefB
	.globl	_PickDirTargetAt
	.globl	pick_dir_target_at
	.globl	_StubB1DA
; pad_retarget (009E00): C held with targeting on (from pad_command): keep a live on-screen marker
; target, else pick_target; a new pad direction moves the marker to the nearest candidate beyond the
; current target in that direction (retarget_dirs) that is also in the agent's facing octant.
pad_retarget:
	lea	_objects.l,a0
	move.w	0x295c(a6),d2
	beq.w	pick_target
	tst.w	0x12(a0,d2.w)
	bmi.w	pick_target
	movem.w	0x4(a0,d2.w),d0-d1
	asr.w	#0x4,d0
	sub.w	_cam_x.w,d0
	cmpi.w	#0x140,d0
	bhi.w	pick_target
	asr.w	#0x5,d1
	sub.w	_cam_y.w,d1
	subi.w	#0x10,d1
	cmpi.w	#0xb0,d1
	bcc.w	pick_target
	tst.b	0x2954(a6)
	beq.s	L_009E44
L_009E42:
	rts
L_009E44:
	move.w	0x2(a6),d1
	bmi.s	L_009E42
	st.b	0x2954(a6)
	move.b	_onscreen_mask.w,d3
	beq.w	L_009D90
	moveq	#0x4,d0
L_009E58:
	lsr.b	#0x1,d0
	cmp.b	d3,d0
	bhi.s	L_009E58
	move.w	d0,d3
	lea	_onscreen_list.w,a1
	move.w	d2,d6
	move.w	(a1)+,d0
	beq.w	L_009D90
	moveq	#0x10,d5
	add.w	_cam_y.w,d5
	lsl.w	#0x5,d5
	movem.l	a2/a4-a5,-(a7)
	moveq	#0x10,d4
	add.b	0x18(a3),d4
	lsr.b	#0x5,d4
	add.w	d4,d4
	lea	octant_tests(pc),a2
	adda.w	0(a2,d4.w),a2
	subq.w	#0x4,a7
	add.w	d1,d1
	add.w	d1,d1
	jmp	retarget_dirs(pc,d1.w)
; retarget_dirs (009E94): pad_retarget dispatch by pad direction (8).
retarget_dirs:
	bra.w	L_009EB4
	bra.w	L_009F04
	bra.w	L_009F5C
	bra.w	L_009FAE
	bra.w	L_00A00A
	bra.w	L_00A05E
	bra.w	L_00A0BA
	bra.w	L_00A10C
L_009EB4:
	move.w	0x6(a0,d6.w),d4
	lea	L_009EEC(pc),a4
	lea	L_009EF0(pc),a5
L_009EC0:
	cmp.w	d0,d3
	bne.s	L_009EF2
	swap	d3
	move.w	(a1),d7
	move.w	0x6(a0,d7.w),d3
	cmp.w	d4,d3
	bcc.s	L_009EF0
	cmp.w	d5,d3
	bcs.s	L_009EF0
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_009EEC:
	move.w	d3,d5
	move.w	d7,d2
L_009EF0:
	swap	d3
L_009EF2:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_009EC0
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_009F04:
	move.w	0x4(a0,d6.w),d4
	lea	L_009F44(pc),a4
	lea	L_009F48(pc),a5
L_009F10:
	cmp.w	d0,d3
	bne.s	L_009F4A
	swap	d3
	move.w	(a1),d7
	cmp.w	0x4(a0,d7.w),d4
	bcc.s	L_009F48
	move.w	0x6(a0,d7.w),d3
	cmp.w	0x6(a0,d6.w),d3
	bcc.s	L_009F48
	cmp.w	d5,d3
	bcs.s	L_009F48
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_009F44:
	move.w	d3,d5
	move.w	d7,d2
L_009F48:
	swap	d3
L_009F4A:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_009F10
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_009F5C:
	moveq	#-1,d4
	move.w	0x4(a0,d6.w),d5
	lea	L_009F96(pc),a4
	lea	L_009F9A(pc),a5
L_009F6A:
	cmp.w	d0,d3
	bne.s	L_009F9C
	swap	d3
	move.w	(a1),d7
	move.w	0x4(a0,d7.w),d0
	cmp.w	d5,d0
	bls.s	L_009F9A
	cmp.w	d4,d0
	bhi.s	L_009F9A
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_009F96:
	move.w	d0,d4
	move.w	d7,d2
L_009F9A:
	swap	d3
L_009F9C:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_009F6A
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_009FAE:
	addi.w	#0x1600,d5
	move.w	0x4(a0,d6.w),d4
	lea	L_009FF2(pc),a4
	lea	L_009FF6(pc),a5
L_009FBE:
	cmp.w	d0,d3
	bne.s	L_009FF8
	swap	d3
	move.w	(a1),d7
	cmp.w	0x4(a0,d7.w),d4
	bcc.s	L_009FF6
	move.w	0x6(a0,d7.w),d3
	cmp.w	0x6(a0,d6.w),d3
	bls.s	L_009FF6
	cmp.w	d5,d3
	bhi.s	L_009FF6
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_009FF2:
	move.w	d3,d5
	move.w	d7,d2
L_009FF6:
	swap	d3
L_009FF8:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_009FBE
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_00A00A:
	addi.w	#0x1600,d5
	move.w	0x6(a0,d6.w),d4
	lea	L_00A046(pc),a4
	lea	L_00A04A(pc),a5
L_00A01A:
	cmp.w	d0,d3
	bne.s	L_00A04C
	swap	d3
	move.w	(a1),d7
	move.w	0x6(a0,d7.w),d3
	cmp.w	d4,d3
	bls.s	L_00A04A
	cmp.w	d5,d3
	bhi.s	L_00A04A
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_00A046:
	move.w	d3,d5
	move.w	d7,d2
L_00A04A:
	swap	d3
L_00A04C:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_00A01A
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_00A05E:
	addi.w	#0x1600,d5
	move.w	0x4(a0,d6.w),d4
	lea	L_00A0A2(pc),a4
	lea	L_00A0A6(pc),a5
L_00A06E:
	cmp.w	d0,d3
	bne.s	L_00A0A8
	swap	d3
	move.w	(a1),d7
	cmp.w	0x4(a0,d7.w),d4
	bls.s	L_00A0A6
	move.w	0x6(a0,d7.w),d3
	cmp.w	0x6(a0,d6.w),d3
	bls.s	L_00A0A6
	cmp.w	d5,d3
	bhi.s	L_00A0A6
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_00A0A2:
	move.w	d3,d5
	move.w	d7,d2
L_00A0A6:
	swap	d3
L_00A0A8:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_00A06E
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_00A0BA:
	moveq	#0x0,d4
	move.w	0x4(a0,d6.w),d5
	lea	L_00A0F4(pc),a4
	lea	L_00A0F8(pc),a5
L_00A0C8:
	cmp.w	d0,d3
	bne.s	L_00A0FA
	swap	d3
	move.w	(a1),d7
	move.w	0x4(a0,d7.w),d0
	cmp.w	d5,d0
	bcc.s	L_00A0F8
	cmp.w	d4,d0
	bcs.s	L_00A0F8
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_00A0F4:
	move.w	d0,d4
	move.w	d7,d2
L_00A0F8:
	swap	d3
L_00A0FA:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_00A0C8
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
L_00A10C:
	move.w	0x4(a0,d6.w),d4
	lea	L_00A14C(pc),a4
	lea	L_00A150(pc),a5
L_00A118:
	cmp.w	d0,d3
	bne.s	L_00A152
	swap	d3
	move.w	(a1),d7
	cmp.w	0x4(a0,d7.w),d4
	bls.s	L_00A150
	move.w	0x6(a0,d7.w),d3
	cmp.w	0x6(a0,d6.w),d3
	bcc.s	L_00A150
	cmp.w	d5,d3
	bcs.s	L_00A150
	movem.w	0x4(a0,d7.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,(a7)
	bsr.w	_Angle
	jmp	(a2)
L_00A14C:
	move.w	d3,d5
	move.w	d7,d2
L_00A150:
	swap	d3
L_00A152:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_00A118
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
	move.w	d2,0x295c(a6)
	rts
; main_entry (00A164): Entry from hw_start: run the C program (c_start); when it returns, the next
; VBlank jumps to the reset code (0x200).
main_entry:
	bsr.w	c_start
	move.l	#0x200,_vint_handler.w
L_00A170:
	bra.s	L_00A170
; _SetupMissionScreen (00A172): C: SetupMissionScreen() -> setup_mission_screen.
_SetupMissionScreen:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.s	setup_mission_screen
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; setup_mission_screen (00A17E): Mission screen: init_screen, the map's palettes (ROM 0x2B790 by
; _map_palette), load_map_tiles, the people sprites (ROM 0x2BC22 at tile 0x428), the mission variant's
; sprites (cur_mission & 3: ROM 0x2E086 at 0x78A, ROM 0x2DC38 at 0x531, _mission_tile_attr), 4 sets from
; ROM 0x2F9EC from tile 0x5E1 (_mission_tiles), init_mission_panel.
setup_mission_screen:
	moveq	#0x0,d0
	bsr.w	init_screen
	move.w	_map_palette.w,d0
	lea	0x2b790.l,a1
	add.w	d0,d0
	adda.w	-0x2(a1,d0.w),a1
	lea	_pal_src.w,a0
	moveq	#0x20,d1
	moveq	#0x3,d0
L_00A19C:
	move.l	a1,(a0)+
	adda.w	d1,a1
	dbra	d0,L_00A19C
	bsr.w	load_map_tiles
	lea	0x2bc22.l,a1
	move.w	#0x428,d0
	bsr.w	unpack_tiles_at
	bsr.w	vram_alloc
	move.w	_cur_mission.l,d0
	andi.w	#0x3,d0
	lea	0x2e086.l,a1
	add.w	d0,d0
	adda.w	0(a1,d0.w),a1
	move.w	#0x78a,d0
	bsr.w	unpack_tiles_at
	move.w	_cur_mission.l,d0
	andi.w	#0x3,d0
	lea	0x2dc38.l,a1
	add.w	d0,d0
	move.w	0x8(a1,d0.w),_mission_tile_attr.w
	tst.w	d0
	beq.s	L_00A200
	adda.w	0(a1,d0.w),a1
	move.w	#0x531,d0
	bsr.w	unpack_tiles_at
L_00A200:
	move.w	_vram_next.w,-(a7)
	move.w	#0x5e1,_vram_next.w
	moveq	#0x3,d7
	lea	_mission_tiles.w,a6
L_00A210:
	moveq	#0x3,d0
	sub.w	d7,d0
	add.w	d0,d0
	lea	0x2f9ec.l,a1
	adda.w	0(a1,d0.w),a1
	bsr.w	unpack_tiles
	subi.w	#0x5e1,d0
	move.w	d0,(a6)+
	dbra	d7,L_00A210
	move.w	(a7)+,_vram_next.w
	bsr.w	init_mission_panel
	rts
; _FixedSprites (00A238): C: FixedSprites(): remember the list length (_fixed_sprite_len) and add the 2
; sprites that stay first in the list (pieces 0x6A8, 0x6A4).
_FixedSprites:
	move.w	_sprite_len.w,_fixed_sprite_len.w
	lea	0x6a8.w,a0
	moveq	#0x0,d0
	move.w	#0x130,d1
	moveq	#0x0,d2
	bsr.w	queue_sprite_hw
	subq.w	#0x4,a0
	moveq	#0x1,d0
	bra.w	queue_sprite_hw
; _BlankSprites (00A256): C: BlankSprites(): unless the list is nearly full, append 6 blank sprites
; (tile 0) 32 lines apart from y 0x78 + (_anim_ticks & 7).
_BlankSprites:
	cmpi.w	#0x248,_sprite_len.w
	bhi.s	L_00A2A8
	move.l	d3,-(a7)
	move.l	d4,-(a7)
	lea	_sprite_len.w,a0
	move.w	(a0)+,d0
	addq.w	#0x8,d0
	adda.w	d0,a0
	lsr.w	#0x3,d0
	move.b	d0,_sprite_list+0x10+3.w
	move.w	0x6a8.w,d2
	move.b	d0,d2
	moveq	#0x5,d4
	moveq	#0x20,d3
	moveq	#0x1,d0
	moveq	#0x7,d1
	and.w	_anim_ticks.w,d1
	addi.w	#0x78,d1
L_00A288:
	addq.b	#0x1,d2
	move.w	d1,(a0)+
	move.w	d2,(a0)+
	move.l	d0,(a0)+
	add.w	d3,d1
	dbra	d4,L_00A288
	clr.b	-0x5(a0)
	suba.l	#_sprite_list+8,a0
	move.w	a0,_sprite_len.w
	move.l	(a7)+,d4
	move.l	(a7)+,d3
L_00A2A8:
	rts
; _OverlayClear (00A2AA): C: OverlayClear() -> overlay_clear.
_OverlayClear:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	overlay_clear
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _OverlayMap (00A2B8): C: OverlayMap() -> overlay_map.
_OverlayMap:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	overlay_map
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _OverlayUpload (00A2C6): C: OverlayUpload() -> overlay_upload.
_OverlayUpload:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	overlay_upload
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _DrawLine (00A2D4): C: DrawLine(x0, y0, x1, y1, colour) -> overlay_line.
_DrawLine:
	movem.l	d3-d7,-(a7)
	movem.w	0x18(a7),d0-d3
	move.l	#0x8000,d7
	move.b	0x21(a7),d7
	lsl.b	#0x4,d7
	swap	d7
	move.b	0x21(a7),d7
	bsr.w	overlay_line
	movem.l	(a7)+,d3-d7
	rts
; overlay_setup (00A2FA): Set up the overlay: tile number and attributes d0 for its first tile, tile
; memory a0 of d1 bytes.
overlay_setup:
	move.w	d0,_line_attr.l
	move.l	a0,_line_tiles.l
	lsr.w	#0x8,d1
	subq.w	#0x1,d1
	move.w	d1,_line_count.l
	rts
; overlay_clear (00A312): Clear the overlay: the 40x21 cell map (_line_map), the cell -> tile pointers
; (_line_cells) and the tile memory; tiles are taken again from the start.
overlay_clear:
	moveq	#0x0,d0
	lea	_line_map.l,a0
	moveq	#0x14,d2
L_00A31C:
	moveq	#0x13,d1
L_00A31E:
	move.l	d0,(a0)+
	dbra	d1,L_00A31E
	dbra	d2,L_00A31C
	lea	_line_cells.l,a0
	moveq	#0x0,d0
	moveq	#0x68,d1
L_00A332:
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	dbra	d1,L_00A332
	movea.l	_line_tiles.l,a0
	move.w	a0,_line_next.l
	moveq	#0x0,d0
	move.w	_line_count.l,d1
	jmp	fill_longs(pc)
; overlay_map (00A356): Write the tile of every cell the overlay uses into _line_map (with the overlay
; attributes).
overlay_map:
	move.w	_line_attr.l,d0
	lea	_line_map.l,a0
	lea	_line_cells.l,a1
	move.l	_line_tiles.l,d1
	sub.l	_ram_start.l,d1
	moveq	#0x14,d7
L_00A376:
	moveq	#0x27,d6
L_00A378:
	move.w	(a1)+,d2
	beq.s	L_00A38A
	sub.w	d1,d2
	lsr.w	#0x5,d2
	add.w	d0,d2
	or.w	d2,(a0)+
	dbra	d6,L_00A378
	bra.s	L_00A390
L_00A38A:
	addq.w	#0x2,a0
	dbra	d6,L_00A378
L_00A390:
	dbra	d7,L_00A376
	rts
; overlay_upload (00A396): DMA the overlay tiles used so far to VRAM.
overlay_upload:
	move.w	_line_attr.l,d1
	andi.w	#0x7ff,d1
	movea.l	_line_tiles.l,a1
	move.w	_line_next.l,d2
	sub.w	a1,d2
	beq.s	L_00A3B6
	lsr.w	#0x1,d2
	jmp	dma_to_tile(pc)
L_00A3B6:
	rts
; overlay_line (00A3B8): Draw a line from x0 d0, y0 d1 to x1 d2, y1 d3 in colour d7 into the overlay
; (Bresenham, 4 pixels per byte pair), clipped to rows 8-175; tiles are allocated per cell as the line
; reaches it.
overlay_line:
	move.w	d1,d6
	bsr.w	line_outcode_y
	move.w	d4,d5
	move.w	d3,d6
	bsr.w	line_outcode_y
	move.b	d4,d6
	and.b	d5,d6
	beq.s	L_00A3E4
	rts
; line_outcode_y (00A3CE): Outcode of y d6: 1 above row 8, 2 below row 175.
line_outcode_y:
	moveq	#0x0,d4
	cmpi.w	#0x8,d6
	bge.s	L_00A3DA
	addq.w	#0x1,d4
	rts
L_00A3DA:
	cmpi.w	#0xaf,d6
	ble.s	L_00A3E2
	addq.w	#0x2,d4
L_00A3E2:
	rts
L_00A3E4:
	sub.w	d0,d2
	bmi.s	L_00A3F0
	neg.w	d2
	sub.w	d2,d0
	exg.l	d1,d3
	exg.l	d4,d5
L_00A3F0:
	neg.w	d2
	lsr.w	#0x1,d0
	bcs.s	L_00A3F8
	swap	d7
L_00A3F8:
	moveq	#0x3,d6
	and.w	d0,d6
	eor.w	d6,d0
	lsr.w	#0x1,d0
	lea	_line_cells.l,a1
	adda.w	d0,a1
	move.w	d3,-(a7)
	cmp.w	d1,d3
	blt.w	L_00A5A0
	sub.w	d1,d3
	tst.b	d5
	beq.s	L_00A41E
	cmp.w	d2,d3
	bls.s	L_00A440
	bra.w	L_00A522
L_00A41E:
	moveq	#0x7,d5
	and.w	d1,d5
	eor.w	d5,d1
	move.w	d1,d0
	add.w	d1,d1
	add.w	d1,d1
	add.w	d0,d1
	add.w	d1,d1
	add.w	d5,d5
	add.w	d5,d5
	adda.w	d1,a1
	suba.w	#0x50,a1
	cmp.w	d2,d3
	bls.s	L_00A46C
	bra.w	L_00A54A
L_00A440:
	neg.w	d1
	addq.w	#0x7,d1
	movea.w	d1,a0
	moveq	#0x0,d0
	move.w	d2,d4
	lsr.w	#0x1,d4
L_00A44C:
	addq.w	#0x1,d0
	swap	d7
	bpl.s	L_00A45A
	subq.w	#0x1,d6
	bcc.s	L_00A45A
	subq.w	#0x2,a1
	moveq	#0x3,d6
L_00A45A:
	sub.w	d3,d4
	bcc.s	L_00A44C
	add.w	d2,d4
	dbra	d1,L_00A44C
	move.w	d2,d1
	sub.w	d0,d1
	moveq	#0x0,d5
	bra.s	L_00A474
L_00A46C:
	move.w	d2,d1
	move.w	d2,d4
	lsr.w	#0x1,d4
	suba.w	a0,a0
L_00A474:
	move.w	(a7)+,d0
	subi.w	#0xaf,d0
	ble.s	L_00A4D2
	move.w	d3,d1
	sub.w	a0,d1
	sub.w	d0,d1
L_00A482:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A48C:
	or.b	d7,(a0)
	swap	d7
	bpl.s	L_00A4B2
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A4B2
	subq.w	#0x2,a1
	moveq	#0x3,d6
	sub.w	d3,d4
	bcc.s	L_00A482
	add.w	d2,d4
	addq.w	#0x4,a0
	addq.w	#0x4,d5
	andi.w	#0x1c,d5
	beq.s	L_00A4C8
	dbra	d1,L_00A482
	rts
L_00A4B2:
	sub.w	d3,d4
	bcc.s	L_00A48C
	add.w	d2,d4
	addq.w	#0x4,a0
	addq.w	#0x4,d5
	andi.w	#0x1c,d5
	beq.s	L_00A4C8
	dbra	d1,L_00A48C
	rts
L_00A4C8:
	adda.w	#0x50,a1
	dbra	d1,L_00A482
	rts
L_00A4D2:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A4DC:
	or.b	d7,(a0)
	swap	d7
	bpl.s	L_00A502
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A502
	subq.w	#0x2,a1
	moveq	#0x3,d6
	sub.w	d3,d4
	bcc.s	L_00A4FC
	add.w	d2,d4
	addq.w	#0x4,a0
	addq.w	#0x4,d5
	andi.w	#0x1c,d5
	beq.s	L_00A518
L_00A4FC:
	dbra	d1,L_00A4D2
	rts
L_00A502:
	sub.w	d3,d4
	bcc.s	L_00A512
	add.w	d2,d4
	addq.w	#0x4,a0
	addq.w	#0x4,d5
	andi.w	#0x1c,d5
	beq.s	L_00A518
L_00A512:
	dbra	d1,L_00A4DC
	rts
L_00A518:
	adda.w	#0x50,a1
	dbra	d1,L_00A4D2
	rts
L_00A522:
	neg.w	d1
	addq.w	#0x8,d1
	move.w	d1,d5
	move.w	d3,d4
	lsr.w	#0x1,d4
L_00A52C:
	sub.w	d2,d4
	bcc.s	L_00A53E
	add.w	d3,d4
	swap	d7
	bpl.s	L_00A53E
	subq.w	#0x1,d6
	bcc.s	L_00A53E
	subq.w	#0x2,a1
	moveq	#0x3,d6
L_00A53E:
	dbra	d1,L_00A52C
	move.w	d3,d1
	sub.w	d5,d1
	moveq	#0x0,d5
	bra.s	L_00A550
L_00A54A:
	move.w	d3,d4
	lsr.w	#0x1,d4
	move.w	d3,d1
L_00A550:
	move.w	(a7)+,d0
	subi.w	#0xaf,d0
	ble.s	L_00A55A
	sub.w	d0,d1
L_00A55A:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A564:
	or.b	d7,(a0)
	addq.w	#0x4,a0
	addq.w	#0x4,d5
	sub.w	d2,d4
	bcc.s	L_00A58A
L_00A56E:
	add.w	d3,d4
	swap	d7
	bpl.s	L_00A58A
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A58A
	subq.w	#0x2,a1
	moveq	#0x3,d6
	andi.w	#0x1c,d5
	beq.s	L_00A596
	dbra	d1,L_00A55A
	rts
L_00A58A:
	andi.w	#0x1c,d5
	beq.s	L_00A596
	dbra	d1,L_00A564
	rts
L_00A596:
	adda.w	#0x50,a1
	dbra	d1,L_00A55A
	rts
L_00A5A0:
	sub.w	d1,d3
	neg.w	d3
	tst.b	d5
	beq.s	L_00A5B4
	adda.w	#0x640,a1
	cmp.w	d2,d3
	bls.s	L_00A5D6
	bra.w	L_00A6AA
L_00A5B4:
	moveq	#0x7,d5
	and.w	d1,d5
	eor.w	d5,d1
	move.w	d1,d0
	add.w	d1,d1
	add.w	d1,d1
	add.w	d0,d1
	add.w	d1,d1
	add.w	d5,d5
	add.w	d5,d5
	adda.w	d1,a1
	suba.w	#0x50,a1
	cmp.w	d2,d3
	bls.s	L_00A602
	bra.w	L_00A6D2
L_00A5D6:
	subi.w	#0xb0,d1
	movea.w	d1,a0
	moveq	#0x0,d0
	move.w	d2,d4
	lsr.w	#0x1,d4
L_00A5E2:
	addq.w	#0x1,d0
	swap	d7
	bpl.s	L_00A5F0
	subq.w	#0x1,d6
	bcc.s	L_00A5F0
	subq.w	#0x2,a1
	moveq	#0x3,d6
L_00A5F0:
	sub.w	d3,d4
	bcc.s	L_00A5E2
	add.w	d2,d4
	dbra	d1,L_00A5E2
	move.w	d2,d1
	sub.w	d0,d1
	moveq	#0x1c,d5
	bra.s	L_00A60A
L_00A602:
	move.w	d2,d1
	move.w	d2,d4
	lsr.w	#0x1,d4
	suba.w	a0,a0
L_00A60A:
	move.w	(a7)+,d0
	subq.w	#0x8,d0
	bge.s	L_00A660
	move.w	d3,d1
	sub.w	a0,d1
	add.w	d0,d1
L_00A616:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A620:
	or.b	d7,(a0)
	swap	d7
	bpl.s	L_00A642
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A642
	subq.w	#0x2,a1
	moveq	#0x3,d6
	sub.w	d3,d4
	bcc.s	L_00A616
	add.w	d2,d4
	subq.w	#0x4,a0
	subq.w	#0x4,d5
	bcs.s	L_00A654
	dbra	d1,L_00A616
	rts
L_00A642:
	sub.w	d3,d4
	bcc.s	L_00A620
	add.w	d2,d4
	subq.w	#0x4,a0
	subq.w	#0x4,d5
	bcs.s	L_00A654
	dbra	d1,L_00A620
	rts
L_00A654:
	suba.w	#0x50,a1
	moveq	#0x1c,d5
	dbra	d1,L_00A616
	rts
L_00A660:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A66A:
	or.b	d7,(a0)
	swap	d7
	bpl.s	L_00A68C
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A68C
	subq.w	#0x2,a1
	moveq	#0x3,d6
	sub.w	d3,d4
	bcc.s	L_00A686
	add.w	d2,d4
	subq.w	#0x4,a0
	subq.w	#0x4,d5
	bcs.s	L_00A69E
L_00A686:
	dbra	d1,L_00A660
	rts
L_00A68C:
	sub.w	d3,d4
	bcc.s	L_00A698
	add.w	d2,d4
	subq.w	#0x4,a0
	subq.w	#0x4,d5
	bcs.s	L_00A69E
L_00A698:
	dbra	d1,L_00A66A
	rts
L_00A69E:
	suba.w	#0x50,a1
	moveq	#0x1c,d5
	dbra	d1,L_00A660
	rts
L_00A6AA:
	subi.w	#0xaf,d1
	move.w	d1,d5
	move.w	d3,d4
	lsr.w	#0x1,d4
L_00A6B4:
	sub.w	d2,d4
	bcc.s	L_00A6C6
	add.w	d3,d4
	swap	d7
	bpl.s	L_00A6C6
	subq.w	#0x1,d6
	bcc.s	L_00A6C6
	subq.w	#0x2,a1
	moveq	#0x3,d6
L_00A6C6:
	dbra	d1,L_00A6B4
	move.w	d3,d1
	sub.w	d5,d1
	moveq	#0x1c,d5
	bra.s	L_00A6D8
L_00A6D2:
	move.w	d3,d4
	lsr.w	#0x1,d4
	move.w	d3,d1
L_00A6D8:
	move.w	(a7)+,d0
	subq.w	#0x8,d0
	bge.s	L_00A6E0
	add.w	d0,d1
L_00A6E0:
	bsr.w	overlay_cell_tile
	movea.l	d0,a0
	adda.w	d5,a0
	adda.w	d6,a0
L_00A6EA:
	or.b	d7,(a0)
	subq.w	#0x4,a0
	sub.w	d2,d4
	bcc.s	L_00A70C
	add.w	d3,d4
	swap	d7
	bpl.s	L_00A70C
	subq.w	#0x1,a0
	subq.w	#0x1,d6
	bcc.s	L_00A70C
	subq.w	#0x2,a1
	moveq	#0x3,d6
	subq.w	#0x4,d5
	bcs.s	L_00A716
	dbra	d1,L_00A6E0
	rts
L_00A70C:
	subq.w	#0x4,d5
	bcs.s	L_00A716
	dbra	d1,L_00A6EA
	rts
L_00A716:
	suba.w	#0x50,a1
	moveq	#0x1c,d5
	dbra	d1,L_00A6E0
	rts
; overlay_cell_tile (00A722): The overlay tile of cell a1, allocated on first use. Out: d0 = its
; address.
overlay_cell_tile:
	moveq	#-1,d0
	move.w	(a1),d0
	bne.s	L_00A738
	move.w	_line_next.l,d0
	move.w	d0,(a1)
	addi.w	#0x20,_line_next.l
L_00A738:
	rts
; overlay_glyph (00A73A): Draw glyph a0 (d6 rows of 8 pixels, a byte per pixel pair, 0 = transparent)
; into the overlay at pixel x d0, y d1 (the bitmap font of put_char_bitmap); tiles are allocated as
; needed.
overlay_glyph:
	subq.w	#0x8,d1
	moveq	#0x6,d5
	and.w	d0,d5
	lsr.w	#0x3,d0
	moveq	#0x7,d4
	and.w	d1,d4
	eor.w	d4,d1
	add.w	d1,d0
	add.w	d1,d1
	add.w	d1,d1
	add.w	d0,d1
	add.w	d1,d1
	moveq	#0x7,d3
	add.w	d6,d3
	add.w	d4,d3
	lsr.w	#0x3,d3
	add.w	d5,d5
	beq.s	L_00A790
	moveq	#0x2,d2
	bsr.w	overlay_alloc_rect
	move.w	d4,d0
	neg.w	d4
	addq.w	#0x8,d4
	add.w	d0,d0
	add.w	d0,d0
	move.w	d6,d3
	subq.w	#0x1,d3
	lea	_line_cells.l,a1
	adda.w	d1,a1
	moveq	#-1,d1
	jmp	glyph_shift_table(pc,d5.w)
; glyph_shift_table (00A780): overlay_glyph dispatch by pixel offset in the cell (0, 2, 4, 6).
glyph_shift_table:
	.byte	0x60,0x00,0x00,0x2a
	bra.w	L_00A7F2
	bra.w	L_00A84A
	bra.w	L_00A8A2
L_00A790:
	bsr.w	overlay_alloc_column
	move.w	d4,d0
	neg.w	d4
	addq.w	#0x8,d4
	add.w	d0,d0
	add.w	d0,d0
	move.w	d6,d3
	subq.w	#0x1,d3
	lea	_line_cells.l,a1
	adda.w	d1,a1
	moveq	#-1,d1
	move.w	(a1),d1
	movea.l	d1,a2
	adda.w	d0,a2
	cmp.w	d4,d3
	blt.s	L_00A7CA
L_00A7B6:
	sub.w	d4,d3
	subq.w	#0x1,d4
	bsr.s	glyph_rows_0
	adda.w	#0x50,a1
	move.w	(a1),d1
	movea.l	d1,a2
	moveq	#0x8,d4
	cmp.w	d4,d3
	bge.s	L_00A7B6
L_00A7CA:
	move.w	d3,d4
; glyph_rows_0 (00A7CC): Copy d4 + 1 glyph rows into one cell column (offset 0).
glyph_rows_0:
	move.b	(a0)+,d0
	bne.s	L_00A7D2
	move.b	(a2),d0
L_00A7D2:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A7DA
	move.b	(a2),d0
L_00A7DA:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A7E2
	move.b	(a2),d0
L_00A7E2:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A7EA
	move.b	(a2),d0
L_00A7EA:
	move.b	d0,(a2)+
	dbra	d4,glyph_rows_0
	rts
L_00A7F2:
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	adda.w	d0,a2
	adda.w	d0,a3
	cmp.w	d4,d3
	blt.s	L_00A81E
L_00A804:
	sub.w	d4,d3
	subq.w	#0x1,d4
	bsr.s	glyph_rows_2
	adda.w	#0x50,a1
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	moveq	#0x8,d4
	cmp.w	d4,d3
	bge.s	L_00A804
L_00A81E:
	move.w	d3,d4
; glyph_rows_2 (00A820): Glyph rows across two cells (offset 2).
glyph_rows_2:
	addq.w	#0x1,a2
	move.b	(a0)+,d0
	bne.s	L_00A828
	move.b	(a2),d0
L_00A828:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A830
	move.b	(a2),d0
L_00A830:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A838
	move.b	(a2),d0
L_00A838:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A840
	move.b	(a3),d0
L_00A840:
	move.b	d0,(a3)+
	addq.w	#0x3,a3
	dbra	d4,glyph_rows_2
	rts
L_00A84A:
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	adda.w	d0,a2
	adda.w	d0,a3
	cmp.w	d4,d3
	blt.s	L_00A876
L_00A85C:
	sub.w	d4,d3
	subq.w	#0x1,d4
	bsr.s	glyph_rows_4
	adda.w	#0x50,a1
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	moveq	#0x8,d4
	cmp.w	d4,d3
	bge.s	L_00A85C
L_00A876:
	move.w	d3,d4
; glyph_rows_4 (00A878): Glyph rows across two cells (offset 4).
glyph_rows_4:
	addq.w	#0x2,a2
	move.b	(a0)+,d0
	bne.s	L_00A880
	move.b	(a2),d0
L_00A880:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A888
	move.b	(a2),d0
L_00A888:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A890
	move.b	(a3),d0
L_00A890:
	move.b	d0,(a3)+
	move.b	(a0)+,d0
	bne.s	L_00A898
	move.b	(a3),d0
L_00A898:
	move.b	d0,(a3)+
	addq.w	#0x2,a3
	dbra	d4,glyph_rows_4
	rts
L_00A8A2:
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	adda.w	d0,a2
	adda.w	d0,a3
	cmp.w	d4,d3
	blt.s	L_00A8CE
L_00A8B4:
	sub.w	d4,d3
	subq.w	#0x1,d4
	bsr.s	glyph_rows_6
	adda.w	#0x50,a1
	move.w	(a1),d1
	movea.l	d1,a2
	move.w	0x2(a1),d1
	movea.l	d1,a3
	moveq	#0x8,d4
	cmp.w	d4,d3
	bge.s	L_00A8B4
L_00A8CE:
	move.w	d3,d4
; glyph_rows_6 (00A8D0): Glyph rows across two cells (offset 6).
glyph_rows_6:
	addq.w	#0x3,a2
	move.b	(a0)+,d0
	bne.s	L_00A8D8
	move.b	(a2),d0
L_00A8D8:
	move.b	d0,(a2)+
	move.b	(a0)+,d0
	bne.s	L_00A8E0
	move.b	(a3),d0
L_00A8E0:
	move.b	d0,(a3)+
	move.b	(a0)+,d0
	bne.s	L_00A8E8
	move.b	(a3),d0
L_00A8E8:
	move.b	d0,(a3)+
	move.b	(a0)+,d0
	bne.s	L_00A8F0
	move.b	(a3),d0
L_00A8F0:
	move.b	d0,(a3)+
	addq.w	#0x1,a3
	dbra	d4,glyph_rows_6
	rts
; overlay_alloc_rect (00A8FA): Allocate cleared overlay tiles for the unused cells of d2 x d3 cells at
; cell offset d1.
overlay_alloc_rect:
	lea	_line_cells.l,a2
	adda.w	d1,a2
	subq.w	#0x1,d3
	subq.w	#0x1,d2
	movea.w	d2,a3
	moveq	#-1,d0
	move.w	_line_next.l,d0
	movea.l	d0,a1
	moveq	#0x0,d0
L_00A914:
	movea.l	a2,a4
L_00A916:
	tst.w	(a4)
	bne.s	L_00A942
	move.w	a1,(a4)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
L_00A92C:
	dbra	d2,L_00A916
	move.w	a3,d2
	adda.w	#0x50,a2
	dbra	d3,L_00A914
	move.w	a1,_line_next.l
	rts
L_00A942:
	addq.w	#0x2,a4
	bra.s	L_00A92C
; overlay_alloc_column (00A946): Allocate cleared overlay tiles for the unused cells of d3 rows at cell
; offset d1.
overlay_alloc_column:
	lea	_line_cells.l,a2
	adda.w	d1,a2
	subq.w	#0x1,d3
	moveq	#-1,d0
	move.w	_line_next.l,d0
	movea.l	d0,a1
	moveq	#0x0,d0
L_00A95C:
	tst.w	(a2)
	bne.s	L_00A972
	move.w	a1,(a2)
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
	move.l	d0,(a1)+
L_00A972:
	adda.w	#0x50,a2
	dbra	d3,L_00A95C
	move.w	a1,_line_next.l
	rts
; setup_panel_screen (00A982): Panel screens (team, briefing, equipment, mods, research) with panel
; layout a0: unless coming from another panel screen (_prev_screen 2-6), init_screen, the menu tiles
; (ROM 0x1C07D0), a 0x140-tile overlay in _grid, fonts 0x13, -7 and 7, tiles ROM 0x1DC5EC at 0x692, 0xF6
; tiles for _panel_attr and the panel graphics ROM 0x1C10CA (_gfx_tile), and reset the shown/wanted
; flags; then unpack the layout into _tile_buf2 and select list entry 1.
setup_panel_screen:
	movem.l	d3-d7/a2-a6,-(a7)
	move.l	a0,-(a7)
	move.b	_prev_screen.w,d0
	subq.b	#0x2,d0
	cmpi.b	#0x4,d0
	bls.w	L_00AA28
	moveq	#0x0,d0
	bsr.w	init_screen
	lea	0x1c07d0.l,a1
	move.w	#0x2,d0
	bsr.w	unpack_tiles_at
	bsr.w	vram_alloc
	move.w	#0x140,d0
	bsr.w	vram_alloc
	ori.w	#0xa000,d0
	lea	_grid.l,a0
	move.w	#0x2800,d1
	bsr.w	overlay_setup
	moveq	#0x13,d0
	bsr.w	load_font
	moveq	#-7,d0
	bsr.w	load_font
	moveq	#0x7,d0
	bsr.w	load_font
	lea	0x1dc5ec.l,a1
	move.w	#0x692,d0
	bsr.w	unpack_tiles_at
	move.w	#0xf6,d0
	bsr.w	vram_alloc
	addi.w	#0x6000,d0
	move.w	d0,_panel_attr.l
	lea	0x1c10ca.l,a1
	bsr.w	unpack_tiles
	move.w	d0,_gfx_tile.l
	st.b	_body_shown.l
	st.b	_body_wanted.l
	clr.w	_sel_agent_ok.l
	st.b	_weapon_icon_shown.l
	st.b	_weapon_icon_wanted.l
L_00AA28:
	lea	_tile_buf2.l,a2
	movea.l	(a7)+,a1
	moveq	#0x0,d0
	move.w	(a1)+,d0
	bsr.w	unpack
	moveq	#0x1,d0
	moveq	#0x0,d1
	move.w	_gfx_tile.l,d2
	bsr.w	plane_add_from_tile
	moveq	#0x1,d0
	move.w	d0,_list_sel.l
	move.w	d0,_list_count.l
	st.b	_slot_sel.l
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _SetupTeamScreen (00AA60): C: SetupTeamScreen(): panel screen with the portrait layout, plus the
; portraits (ROM 0x1DEF60) at tile 0x770.
_SetupTeamScreen:
	lea	_portrait_panel_gfx,a0
	bsr.w	setup_panel_screen
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1def60.l,a1
	adda.w	(a1),a1
	move.w	#0x770,d0
	bsr.w	unpack_tiles_at
	movem.l	(a7)+,d3-d7/a2-a6
	st.b	_portrait_shown.l
	st.b	_portrait_wanted.l
	rts
; _SetupBriefScreen (00AA90): C: SetupBriefScreen(): panel screen, layout ROM 0x1C546A.
_SetupBriefScreen:
	lea	0x1c546a.l,a0
	bra.w	setup_panel_screen
; _SetupEquipScreen (00AA9A): C: SetupEquipScreen(): panel screen, layout _info_panel_gfx.
_SetupEquipScreen:
	lea	_info_panel_gfx,a0
	bra.w	setup_panel_screen
; _SetupModsScreen (00AAA4): C: SetupModsScreen(): panel screen, layout _mod_panel_gfx.
_SetupModsScreen:
	lea	_mod_panel_gfx,a0
	bra.w	setup_panel_screen
; _SetupResearchScreen (00AAAE): C: SetupResearchScreen(): panel screen, layout ROM 0x1C66AA.
_SetupResearchScreen:
	lea	0x1c66aa.l,a0
	bra.w	setup_panel_screen
; _LoadPanelGfx (00AAB8): C: LoadPanelGfx(layout): unpack another layout into _tile_buf2 with the tile
; offset its first cell had before.
_LoadPanelGfx:
	movea.l	0x4(a7),a1
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x0,d0
	move.w	(a1)+,d0
	lea	_tile_buf2.l,a2
	move.w	(a2),-(a7)
	bsr.w	unpack
	lea	_tile_buf2.l,a0
	move.w	(a7)+,d2
	sub.w	(a0),d2
	move.w	#0x3e7,d3
L_00AADE:
	add.w	d2,(a0)+
	dbra	d3,L_00AADE
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; set_band_palettes (00AAEA): Set the palette bits of _tile_buf2 in bands: 0x370 cells palette 1, then 3
; times 9 cells each of palettes 0, 1, 2 (4 cells), 2, 3.
set_band_palettes:
	lea	_tile_buf2.l,a0
	move.w	#0x1fff,d1
	move.w	#0x2000,d2
	move.w	#0x36f,d4
	bsr.s	set_cells_palette
	moveq	#0x2,d5
L_00AB00:
	move.w	#0x0,d2
	move.w	#0x8,d4
	bsr.s	set_cells_palette
	move.w	#0x2000,d2
	move.w	#0x8,d4
	bsr.s	set_cells_palette
	move.w	#0x4000,d2
	move.w	#0x3,d4
	bsr.s	set_cells_palette
	move.w	#0x4000,d2
	move.w	#0x8,d4
	bsr.s	set_cells_palette
	move.w	#0x6000,d2
	move.w	#0x8,d4
	bsr.s	set_cells_palette
	dbra	d5,L_00AB00
	rts
; set_cells_palette (00AB38): d4 + 1 cells at a0: keep bits d1, add d2.
set_cells_palette:
	move.w	d1,d0
	and.w	(a0),d0
	or.w	d2,d0
	move.w	d0,(a0)+
	dbra	d4,set_cells_palette
	rts
; screen_menu (00AB46): Menu screens with layout a0: unless _keep_screen, init_screen, palettes (ROM
; 0x1BF43A, 0x1BF45A, 0x1BF47A and a copy of the third in _pal_buf with 2 colours changed), menu tiles
; ROM 0x1C07D0 and ROM 0x1B8D3A (_gfx_tile), 8 tiles of colour 15 (_panel_attr); then fonts 0x13 (tile
; 0x680), -7 and 7, tiles ROM 0x1C06D8 (0x780), the background ROM 0x1D9AAC into _tile_buf2 (palette 1
; cells + 0xA000) and the layout into _tile_buf (+0xC000).
screen_menu:
	movem.l	d3-d7/a2-a6,-(a7)
	move.l	a0,-(a7)
	tst.b	_keep_screen.l
	bne.w	L_00ABF0
	moveq	#0x0,d0
	bsr.w	init_screen
	bsr.w	window_fill_0
	move.l	#0x1bf43a,_pal_src+4.w
	move.l	#0x1bf45a,_pal_src+8.w
	move.l	#0x1bf47a,_pal_src.w
	movea.l	_pal_src+8.w,a0
	lea	_pal_buf.l,a1
	move.l	a1,_pal_src+0xc.w
	moveq	#0x7,d0
L_00AB88:
	move.l	(a0)+,(a1)+
	dbra	d0,L_00AB88
	move.w	#0xa62,-0x10(a1)
	move.w	#0x622,-0xc(a1)
	lea	0x1c07d0.l,a1
	move.w	#0x2,d0
	bsr.w	unpack_tiles_at
	bsr.w	vram_alloc
	move.w	#0xb,_vram_next.w
	lea	0x1b8d3a.l,a1
	bsr.w	unpack_tiles
	move.w	d0,_gfx_tile.l
	moveq	#0x8,d0
	bsr.w	vram_alloc
	moveq	#0x0,d1
	move.w	d0,d1
	addi.w	#0x6000,d0
	move.w	d0,_panel_attr.l
	lsl.w	#0x5,d1
	lsl.l	#0x2,d1
	lsr.w	#0x2,d1
	swap	d1
	ori.l	#0x40000000,d1
	move.w	#0xffff,d0
	move.w	#0x80,d2
	bsr.w	vdp_fill
L_00ABF0:
	move.w	#0x7ff,d0
	and.w	_panel_attr.l,d0
	addq.w	#0x8,d0
	move.w	d0,_vram_next.w
	move.w	_vram_next.w,-(a7)
	move.w	#0x680,_vram_next.w
	moveq	#0x13,d0
	bsr.w	load_font
	move.w	#0x780,_vram_next.w
	lea	0x1c06d8.l,a1
	bsr.w	unpack_tiles
	moveq	#-7,d0
	bsr.w	load_font
	moveq	#0x7,d0
	bsr.w	load_font
	move.w	(a7)+,_vram_next.w
	lea	0x1d9aac.l,a1
	lea	_tile_buf2.l,a2
	bsr.s	unpack_map
	moveq	#0x1,d0
	moveq	#0x0,d1
	move.w	#0xa000,d2
	bsr.w	plane_add_by_palette
	movea.l	(a7)+,a1
	lea	_tile_buf.l,a2
	bsr.s	unpack_map
	moveq	#0x0,d0
	moveq	#0x0,d1
	move.w	#0xc000,d2
	bsr.w	plane_add_by_palette
	clr.b	_keep_screen.l
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; unpack_map (00AC6C): Unpack the packed map a1 into a2, adding _gfx_tile to its cells.
unpack_map:
	pea	(a2)
	moveq	#0x0,d0
	move.w	(a1)+,d0
	bsr.w	unpack
	move.w	_gfx_tile.l,d2
	movea.l	(a7)+,a0
	suba.l	a0,a2
	move.w	a2,d3
	lsr.w	#0x1,d3
	subq.w	#0x1,d3
	moveq	#0x0,d1
	bra.w	plane_add_from_tile_at
; _ScreenTitle (00AC8C): C: ScreenTitle(): menu screen ROM 0x1BF49A plus the title logo tiles (ROM
; 0x1C01FC at 0x680).
_ScreenTitle:
	lea	0x1bf49a.l,a0
	bsr.w	screen_menu
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1c01fc.l,a1
	move.w	#0x680,d0
	bsr.w	unpack_tiles_at
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ScreenTitle2 (00ACAE): C: ScreenTitle2(): menu screen ROM 0x1DA036 plus a picture (tiles ROM 0x1BFCBA
; at 0x680, map ROM 0x1C0052) laid over both planes with priority.
_ScreenTitle2:
	lea	0x1da036.l,a0
	bsr.w	screen_menu
	movem.l	d3-d7/a2-a6,-(a7)
	move.w	_gfx_tile.l,-(a7)
	lea	0x1bfcba.l,a1
	move.w	#0x680,d0
	move.w	d0,_gfx_tile.l
	bsr.w	unpack_tiles_at
	lea	0x1c0052.l,a1
	lea	_objects.l,a2
	bsr.s	unpack_map
	move.w	(a7)+,_gfx_tile.l
	move.w	#0x680,d3
	lea	_tile_buf.l,a0
	lea	_tile_buf2.l,a1
	lea	_objects.l,a2
	move.w	#0x8000,d0
	move.w	#0x3e7,d1
L_00AD08:
	move.w	#0x9fff,d2
	and.w	(a2)+,d2
	cmp.w	d3,d2
	beq.s	L_00AD1A
	ori.w	#0x8000,d2
	move.w	d2,(a1)
	move.w	d0,(a0)
L_00AD1A:
	addq.w	#0x2,a0
	addq.w	#0x2,a1
	dbra	d1,L_00AD08
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ScreenMenu (00AD28): C: ScreenMenu(): menu screen ROM 0x1BF49A. Followed by an unreachable third copy
; (lea; bra.w).
_ScreenMenu:
	lea	0x1bf49a.l,a0
	bra.w	screen_menu
	.byte	0x41,0xf9,0x00,0x1b,0xf4,0x9a,0x60,0x00,0xfe,0x0c
; _ScreenMenu2 (00AD3C): C: ScreenMenu2(): the same as ScreenMenu.
_ScreenMenu2:
	lea	0x1bf49a.l,a0
	bra.w	screen_menu
; _FlagSprites (00AD46): C: FlagSprites(x, y): 5 columns of pieces 0x6B8 over 0x6AC, 16 pixels apart
; (first column 11 to the left), tiles from _panel_attr.
_FlagSprites:
	movem.w	0x4(a7),d0-d1
	move.l	d3,-(a7)
	addi.w	#0x80,d0
	addi.w	#0x80,d1
	move.w	_panel_attr.l,d2
	addi.w	#0x8000,d2
	lea	0x6b8.w,a0
	bsr.w	queue_sprite_hw
	addi.w	#0x1b,d1
	lea	0x6ac.w,a0
	bsr.w	queue_sprite_hw
	subi.w	#0x1b,d1
	addi.w	#0xb,d0
	moveq	#0x3,d3
L_00AD7E:
	lea	0x6b8.w,a0
	bsr.w	queue_sprite_hw
	addi.w	#0x1b,d1
	lea	0x6ac.w,a0
	bsr.w	queue_sprite_hw
	subi.w	#0x1b,d1
	addi.w	#0x10,d0
	dbra	d3,L_00AD7E
	move.l	(a7)+,d3
	rts
; _TitleSprites (00ADA2): C: TitleSprites(): the title logo sprites (pieces 0x6C8, 0x6D8 x2 at 8,168;
; 0x6C4, 0x6D4 x3 at 200,176).
_TitleSprites:
	move.l	d3,-(a7)
	move.w	#0x8680,d2
	moveq	#0x8,d0
	move.w	#0xa8,d1
	lea	0x6c8.w,a0
	bsr.w	queue_sprite
	addi.w	#0xc,d2
	addi.w	#0x18,d0
	moveq	#0x1,d3
L_00ADC0:
	lea	0x6d8.w,a0
	bsr.w	queue_sprite_hw
	addi.w	#0x10,d2
	addi.w	#0x20,d0
	dbra	d3,L_00ADC0
	move.w	#0xc8,d0
	move.w	#0xb0,d1
	lea	0x6c4.w,a0
	bsr.w	queue_sprite
	addi.w	#0x9,d2
	addi.w	#0x18,d0
	moveq	#0x2,d3
L_00ADEE:
	lea	0x6d4.w,a0
	bsr.w	queue_sprite_hw
	addi.w	#0xc,d2
	addi.w	#0x20,d0
	dbra	d3,L_00ADEE
	move.l	(a7)+,d3
	rts
; _MenuBox (00AE06): C: MenuBox(x, y, w, h): a framed box of w x h cells in _menu_buf (frame tiles
; 0x8780-0x8788 in its second half).
_MenuBox:
	lea	_menu_buf.l,a0
	moveq	#0x50,d0
	mulu.w	0x6(a7),d0
	adda.w	d0,a0
	move.w	0x4(a7),d0
	add.w	d0,d0
	adda.w	d0,a0
	subq.w	#0x1,0x8(a7)
	move.w	#0x8000,d0
	move.w	#0x8780,d1
	move.w	0x8(a7),d2
	bsr.s	menu_box_row
	addq.w	#0x3,d1
L_00AE30:
	move.w	0x8(a7),d2
	bsr.s	menu_box_row
	subq.w	#0x1,0xa(a7)
	bne.s	L_00AE30
	addq.w	#0x3,d1
	move.w	0x8(a7),d2
; menu_box_row (00AE42): One row of the box: left tile d1, d2 + 1 middle tiles, right tile.
menu_box_row:
	movea.l	a0,a1
	move.w	d1,0x800(a1)
	move.w	d0,(a1)+
	addq.w	#0x1,d1
L_00AE4C:
	move.w	d1,0x800(a1)
	move.w	d0,(a1)+
	dbra	d2,L_00AE4C
	addq.w	#0x1,d1
	move.w	d1,0x800(a1)
	move.w	d0,(a1)+
	subq.w	#0x2,d1
	adda.w	#0x50,a0
	rts
; _ScreenIntro (00AE66): C: ScreenIntro(): init_screen and an overlay of 0x140 tiles (attributes 0xE000)
; in _intro_buf.
_ScreenIntro:
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x0,d0
	bsr.w	init_screen
	move.w	#0x140,d0
	bsr.w	vram_alloc
	ori.w	#0xe000,d0
	lea	_intro_buf.l,a0
	move.w	#0x800,d1
	bsr.w	overlay_setup
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _IntroPalette (00AE90): C: IntroPalette(pal): palette line 2 = pal, colour 0x38 = 0x6AC.
_IntroPalette:
	movea.l	0x4(a7),a0
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x2,d0
	bsr.w	set_palette_line
	move.w	#0x6ac,_palette+0x70.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ScreenBriefA (00AEAA): C: ScreenBriefA(): briefing picture screen: palette ROM 0x1E2A74, map ROM
; 0x1E31AE.
_ScreenBriefA:
	lea	0x1e2a74.l,a0
	lea	0x1e31ae.l,a1
	bra.s	screen_brief
; _ScreenBriefB (00AEB8): C: ScreenBriefB(): briefing picture screen: palette ROM 0x1E31CE, map ROM
; 0x1E38AA.
_ScreenBriefB:
	lea	0x1e31ce.l,a0
	lea	0x1e38aa.l,a1
; screen_brief (00AEC4): Picture screen with palette line 2 = a0 and map a1: init_screen, menu tiles,
; picture tiles ROM 0x1DFFA8 (_gfx_tile), fonts, map into _tile_buf2 (palette 1 cells + 0x4000).
screen_brief:
	movem.l	d3-d7/a2-a6,-(a7)
	move.l	a0,-(a7)
	move.l	a1,-(a7)
	moveq	#0x0,d0
	bsr.w	init_screen
	move.l	(a7)+,_pal_src+8.w
	lea	0x1c07d0.l,a1
	move.w	#0x2,d0
	bsr.w	unpack_tiles_at
	bsr.w	vram_alloc
	lea	0x1dffa8.l,a1
	bsr.w	unpack_tiles
	move.w	d0,_gfx_tile.l
	moveq	#0x13,d0
	bsr.w	load_font
	lea	0x1c06d8.l,a1
	bsr.w	unpack_tiles
	moveq	#-7,d0
	bsr.w	load_font
	moveq	#0x7,d0
	bsr.w	load_font
	movea.l	(a7)+,a1
	lea	_tile_buf2.l,a2
	bsr.w	unpack_map
	moveq	#0x1,d0
	moveq	#0x0,d1
	move.w	#0x4000,d2
	bsr.w	plane_add_by_palette
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _PickDirTargetAt (00AF32): C: PickDirTargetAt(from, list, stride, count) -> pick_dir_target_at;
; returns the chosen entry.
_PickDirTargetAt:
	movem.l	d3-d7/a2-a6,-(a7)
	movem.l	0x2c(a7),a1-a2
	movem.w	0x34(a7),d2-d3
	bsr.w	pick_dir_target_at
	movea.l	a3,a0
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; pick_dir_target_at (00AF4E): On a new pad direction: of the count points (x, y words) at a2, stride
; d2, the nearest one from a1 that lies in that direction (within about 0x14 of it). Out: a3 = it, else
; a1.
pick_dir_target_at:
	movea.l	a1,a3
	tst.b	_pad_lock.w
	beq.s	L_00AF58
L_00AF56:
	rts
L_00AF58:
	move.w	_pad_dir.w,d0
	bmi.s	L_00AF56
	st.b	_pad_lock.w
	subq.w	#0x1,d3
	bcs.s	L_00AF56
	moveq	#-1,d5
	add.w	d0,d0
	add.w	d0,d0
	subq.w	#0x4,a7
	jmp	pick_dir_table(pc,d0.w)
; pick_dir_table (00AF72): pick_dir_target_at dispatch by pad direction.
pick_dir_table:
	bra.w	L_00AF92
	bra.w	L_00AFDA
	bra.w	L_00B026
	bra.w	L_00B06A
	bra.w	L_00B0B6
	bra.w	L_00B0FE
	bra.w	L_00B14A
	bra.w	L_00B18E
L_00AF92:
	move.w	0x2(a1),d4
L_00AF96:
	move.w	0x2(a2),d7
	cmp.w	d4,d7
	bcc.s	L_00AFD0
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0x6c,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00AFD0
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00AFD0
	move.l	d0,d5
	movea.l	a2,a3
L_00AFD0:
	adda.w	d2,a2
	dbra	d3,L_00AF96
	addq.w	#0x4,a7
	rts
L_00AFDA:
	move.w	(a1),d4
L_00AFDC:
	cmp.w	(a2),d4
	bcc.s	L_00B01C
	move.w	0x2(a2),d7
	cmp.w	0x2(a1),d7
	bcc.s	L_00B01C
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0x4c,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B01C
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B01C
	move.l	d0,d5
	movea.l	a2,a3
L_00B01C:
	adda.w	d2,a2
	dbra	d3,L_00AFDC
	addq.w	#0x4,a7
	rts
L_00B026:
	move.w	(a1),d4
L_00B028:
	move.w	(a2),d7
	cmp.w	d4,d7
	bls.s	L_00B060
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0x2c,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B060
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B060
	move.l	d0,d5
	movea.l	a2,a3
L_00B060:
	adda.w	d2,a2
	dbra	d3,L_00B028
	addq.w	#0x4,a7
	rts
L_00B06A:
	move.w	(a1),d4
L_00B06C:
	cmp.w	(a2),d4
	bcc.s	L_00B0AC
	move.w	0x2(a2),d7
	cmp.w	0x2(a1),d7
	bls.s	L_00B0AC
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0xc,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B0AC
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B0AC
	move.l	d0,d5
	movea.l	a2,a3
L_00B0AC:
	adda.w	d2,a2
	dbra	d3,L_00B06C
	addq.w	#0x4,a7
	rts
L_00B0B6:
	move.w	0x2(a1),d4
L_00B0BA:
	move.w	0x2(a2),d7
	cmp.w	d4,d7
	bls.s	L_00B0F4
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0xec,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B0F4
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B0F4
	move.l	d0,d5
	movea.l	a2,a3
L_00B0F4:
	adda.w	d2,a2
	dbra	d3,L_00B0BA
	addq.w	#0x4,a7
	rts
L_00B0FE:
	move.w	(a1),d4
L_00B100:
	cmp.w	(a2),d4
	bls.s	L_00B140
	move.w	0x2(a2),d7
	cmp.w	0x2(a1),d7
	bls.s	L_00B140
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0xcc,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B140
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B140
	move.l	d0,d5
	movea.l	a2,a3
L_00B140:
	adda.w	d2,a2
	dbra	d3,L_00B100
	addq.w	#0x4,a7
	rts
L_00B14A:
	move.w	(a1),d4
L_00B14C:
	move.w	(a2),d7
	cmp.w	d4,d7
	bcc.s	L_00B184
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0xac,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B184
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B184
	move.l	d0,d5
	movea.l	a2,a3
L_00B184:
	adda.w	d2,a2
	dbra	d3,L_00B14C
	addq.w	#0x4,a7
	rts
L_00B18E:
	move.w	(a1),d4
L_00B190:
	cmp.w	(a2),d4
	bls.s	L_00B1D0
	move.w	0x2(a2),d7
	cmp.w	0x2(a1),d7
	bcc.s	L_00B1D0
	move.w	0x2(a2),d0
	sub.w	0x2(a1),d0
	move.w	d0,0x2(a7)
	move.w	(a2),d0
	sub.w	(a1),d0
	move.w	d0,(a7)
	bsr.w	_Angle
	subi.b	#0x8c,d0
	cmpi.b	#0x28,d0
	bcc.s	L_00B1D0
	movem.w	(a7),d0-d1
	muls.w	d0,d0
	muls.w	d1,d1
	add.l	d1,d0
	cmp.l	d0,d5
	bcs.s	L_00B1D0
	move.l	d0,d5
	movea.l	a2,a3
L_00B1D0:
	adda.w	d2,a2
	dbra	d3,L_00B190
	addq.w	#0x4,a7
	rts
; _StubB1DA (00B1DA): C: StubB1DA(): does nothing.
_StubB1DA:
	rts
