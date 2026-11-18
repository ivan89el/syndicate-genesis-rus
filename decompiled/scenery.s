	.include	"hw.inc"
	.text
	.globl	shift_queued_sprites
	.globl	step_agent_sprites
	.globl	finish_agent_sprites
	.globl	load_map_tiles
	.globl	draw_map
	.globl	draw_map_rows_a
	.globl	draw_map_rows_b
	.globl	scroll_map
	.globl	cell_priority_at
	.globl	plane_cell_at
	.globl	_InitSceneryScripts
	.globl	_AnimateBackdrop
	.globl	anim2_step
	.globl	anim1_step
	.globl	write_vdp_16l
	.globl	_AdvanceScenery
	.globl	init_mission_panel
	.globl	put_cells_9x3
	.globl	put_cells_nx3
; shift_queued_sprites (007108): Move every sprite queued in _vram_queue (after the 2 fixed ones, up to
; _scroll_sprite_len) by -d1, -d2.
shift_queued_sprites:
	move.w	d1,d0
	or.w	d2,d0
	beq.s	L_007126
	lea	_vram_queue+0x18.w,a0
	lea	_vram_queue+8.w,a1
	adda.w	_scroll_sprite_len.w,a1
L_00711A:
	sub.w	d1,(a0)
	sub.w	d2,-0x6(a0)
	addq.w	#0x8,a0
	cmpa.l	a0,a1
	bcc.s	L_00711A
L_007126:
	rts
; step_agent_sprites (007128): Smooth scroll: move each _agent_draw record's sprites (the list indices
; kept in the record) by a quarter (NTSC; a third on PAL, step d0) of the record's remaining delta
; (+0xA, +0xC), taken off the remainder (+6, +8).
step_agent_sprites:
	tst.b	_is_pal.w
	bne.s	L_007134
	lea	L_00715E(pc),a3
	bra.s	L_007138
L_007134:
	lea	L_007168(pc),a3
L_007138:
	lea	_vram_queue+0x10.w,a0
	movea.w	_draw_buf_b.w,a1
	moveq	#0x1c,d1
	moveq	#0x3,d2
	move.w	_scroll_sprite_len.w,d6
L_007148:
	tst.w	(a1)
	beq.s	L_0071AA
	lea	0x10(a1),a2
	move.w	(a2)+,d5
	cmp.w	d5,d6
	bcs.s	L_0071AA
	movem.w	0xa(a1),d3-d4
	jmp	(a3)
L_00715E:
	add.w	d0,d3
	add.w	d0,d4
	asr.w	#0x2,d3
	asr.w	#0x2,d4
	bra.s	L_007194
L_007168:
	tst.w	d3
	bmi.s	L_007174
	ext.l	d3
	divu.w	#0x3,d3
	bra.s	L_00717E
L_007174:
	neg.w	d3
	ext.l	d3
	divu.w	#0x3,d3
	neg.w	d3
L_00717E:
	tst.w	d4
	bmi.s	L_00718A
	ext.l	d4
	divu.w	#0x3,d4
	bra.s	L_007194
L_00718A:
	neg.w	d4
	ext.l	d4
	divu.w	#0x3,d4
	neg.w	d4
L_007194:
	sub.w	d3,0x6(a1)
	sub.w	d4,0x8(a1)
L_00719C:
	add.w	d3,0(a0,d5.w)
	add.w	d4,-0x6(a0,d5.w)
	move.w	(a2)+,d5
	cmp.w	d5,d6
	bcc.s	L_00719C
L_0071AA:
	adda.w	d1,a1
	dbra	d2,L_007148
	rts
; finish_agent_sprites (0071B2): Move each _agent_draw record's sprites by its remaining delta (+6, +8).
finish_agent_sprites:
	lea	_vram_queue+0x10.w,a0
	movea.w	_draw_buf_b.w,a1
	moveq	#0x1c,d1
	moveq	#0x3,d2
	move.w	_scroll_sprite_len.w,d6
L_0071C2:
	tst.w	(a1)
	beq.s	L_0071E4
	lea	0x10(a1),a2
	move.w	(a2)+,d5
	cmp.w	d5,d6
	bcs.s	L_0071E4
	movem.w	0x6(a1),d3-d4
L_0071D6:
	add.w	d3,0(a0,d5.w)
	add.w	d4,-0x6(a0,d5.w)
	move.w	(a2)+,d5
	cmp.w	d5,d6
	bcc.s	L_0071D6
L_0071E4:
	adda.w	d1,a1
	dbra	d2,L_0071C2
	rts
; load_map_tiles (0071EC): Mission screen: planes A and B both at VRAM 0xC000 (B shows the lower half
; through _vscroll_b), upload the map's tile graphics from ROM 0x3303E to VRAM 0x20 by the map's run
; list (positive = copy n tiles, negative = go back n tiles), set _scenery_data, reserve 0x426 tiles,
; reset the draw buffers.
load_map_tiles:
	move.w	#0x8230,_vdp_planes.w
	move.w	#0x8406,_vdp_planes+2.w
	move.w	#0x0,_plane_a_attr.w
	move.w	#0x0,_plane_b_attr.w
	bsr.w	vram_alloc_reset
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0x40400000,(a0)
	subq.w	#0x4,a0
	moveq	#0x0,d0
	movea.l	_map_tiles.w,a2
	lea	-0x4(a2),a1
	adda.w	(a1),a1
	move.l	a1,_scenery_data.w
	lea	0x3303e.l,a1
	adda.w	-(a2),a2
	move.b	(a2)+,d1
L_007234:
	bpl.s	L_00723E
	ext.w	d1
	lsl.w	#0x5,d1
	suba.w	d1,a1
	bra.s	L_007256
L_00723E:
	ext.w	d1
	add.w	d1,d0
L_007242:
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	subq.b	#0x1,d1
	bne.s	L_007242
L_007256:
	move.b	(a2)+,d1
	bne.s	L_007234
	move.w	#0x426,d0
	bsr.w	vram_alloc
	clr.b	_vbl_refresh.w
	clr.w	_draw_buf_ofs.w
	move.w	#0xcdd6,_draw_buf_a.w
	move.w	#0xce46,_draw_buf_b.w
	rts
; draw_map (007278): Snap the camera to the 16x8 grid within 0x4B0 x 0x248 and draw the whole visible
; map: buildings (draw_map_rows_a, rows at VRAM 0xC000 and 0xC800) and ground (draw_map_rows_b, rows at
; VRAM 0xD000 and 0xD800).
draw_map:
	clr.l	_hscroll_a.w
	clr.w	_vscroll_a.w
	move.w	#0x100,_vscroll_b.w
	clr.l	_draw_hscroll.w
	lea	_map_buf.w,a5
	movea.l	_map_blocks.w,a4
	movea.l	_map_tiles.w,a2
	movem.w	_cam_x.w,d0-d1
	addq.w	#0x8,d0
	andi.w	#0xfff0,d0
	cmpi.w	#0x4b0,d0
	bls.s	L_0072B2
	bge.s	L_0072AE
	moveq	#0x0,d0
	bra.s	L_0072B2
L_0072AE:
	move.w	#0x4b0,d0
L_0072B2:
	addq.w	#0x4,d1
	andi.w	#0xfff8,d1
	cmpi.w	#0x248,d1
	bls.s	L_0072C8
	bge.s	L_0072C4
	moveq	#0x0,d1
	bra.s	L_0072C8
L_0072C4:
	move.w	#0x248,d1
L_0072C8:
	movem.w	d0-d1,_cam_x.w
	movem.w	d0-d1,_view_org_x.w
	movem.w	d0-d1,_map_scroll_x.w
	movem.w	d0-d1,_map_last_x.w
	lsr.w	#0x4,d0
	lsr.w	#0x3,d1
	move.w	d0,d4
	add.w	d1,d1
	adda.w	d1,a4
	mulu.w	#0x30,d1
	add.w	d1,d0
	adda.w	d0,a5
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.w	#0x8f02,(a0)
	moveq	#0x0,d2
	move.l	#0x50000003,d5
	moveq	#0xf,d7
	bsr.s	draw_map_rows_b
	move.l	#0x40000003,d5
	moveq	#0xf,d7
	bsr.s	draw_map_rows_a
	move.l	#0x58000003,d5
	moveq	#0x5,d7
	bsr.s	draw_map_rows_b
	move.l	#0x48000003,d5
	moveq	#0x9,d7
; draw_map_rows_a (007328): Draw d7 + 1 rows of the building layer from _map_blocks (per row a word
; offset to run-coded blocks: negative = that many empty blocks) at VDP command d5, 20 blocks of 2 cells
; (_map_tiles) per row.
draw_map_rows_a:
	move.l	d5,(a0)
	move.w	(a4)+,d0
	bne.s	L_00733E
	moveq	#0x4,d6
L_007330:
	move.l	d2,(a1)
	move.l	d2,(a1)
	move.l	d2,(a1)
	move.l	d2,(a1)
	dbra	d6,L_007330
	bra.s	L_007378
L_00733E:
	lea	-0x2(a4,d0.w),a3
	moveq	#0x13,d6
	move.w	d4,d3
	beq.s	L_007360
L_007348:
	move.w	(a3)+,d0
	bpl.s	L_00735C
	add.w	d0,d3
	bgt.s	L_007348
L_007350:
	addq.w	#0x1,d3
	bgt.s	L_007360
	move.l	d2,(a1)
	dbra	d6,L_007350
	bra.s	L_007378
L_00735C:
	subq.w	#0x1,d3
	bne.s	L_007348
L_007360:
	move.w	(a3)+,d0
	bpl.s	L_007370
L_007364:
	addq.w	#0x1,d0
	bgt.s	L_007360
	move.l	d2,(a1)
	dbra	d6,L_007364
	bra.s	L_007378
L_007370:
	move.l	0(a2,d0.w),(a1)
	dbra	d6,L_007360
L_007378:
	addi.l	#0x800000,d5
	dbra	d7,draw_map_rows_a
	rts
; draw_map_rows_b (007384): Draw d7 + 1 rows of the ground layer from _map_buf (bytes, 96 per row) at
; VDP command d5, 20 blocks of 2 cells (_map_tiles) per row.
draw_map_rows_b:
	move.l	d5,(a0)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	addi.l	#0x800000,d5
	adda.w	#0x4c,a5
	dbra	d7,draw_map_rows_b
	rts
; scroll_map (007486): Scroll the map by d0, d1 within 0x4C0 x 0x250: update _hscroll_a/b and
; _vscroll_a/b and draw the ground and building cells of the row and column that come into view.
scroll_map:
	movem.w	_map_scroll_x.w,d2-d3
	add.w	d0,d2
	add.w	d1,d3
	cmpi.w	#0x4c0,d2
	bls.s	L_0074A0
	bge.s	L_00749C
	moveq	#0x0,d2
	bra.s	L_0074A0
L_00749C:
	move.w	#0x4c0,d2
L_0074A0:
	move.w	d2,d0
	sub.w	_map_scroll_x.w,d0
	cmpi.w	#0x250,d3
	bls.s	L_0074B6
	bge.s	L_0074B2
	moveq	#0x0,d3
	bra.s	L_0074B6
L_0074B2:
	move.w	#0x250,d3
L_0074B6:
	move.w	d3,d1
	sub.w	_map_scroll_y.w,d1
	movem.w	d2-d3,_map_scroll_x.w
	moveq	#0x0,d5
	move.w	_map_last_y.w,d4
	move.w	d3,_map_last_y.w
	tst.w	d1
	beq.s	L_00750A
	bpl.s	L_0074DE
	eor.w	d4,d3
	andi.w	#0xfff8,d3
	beq.s	L_0074F6
	moveq	#-1,d5
	bra.s	L_0074F6
L_0074DE:
	eor.w	d4,d3
	andi.w	#0x7,d4
	beq.s	L_0074F4
	andi.w	#0xfff8,d3
	beq.s	L_0074F6
	moveq	#0x7,d3
	and.w	_map_scroll_y.w,d3
	beq.s	L_0074F6
L_0074F4:
	moveq	#0x1,d5
L_0074F6:
	add.w	_vscroll_a.w,d1
	andi.w	#0x1ff,d1
	move.w	d1,_vscroll_a.w
	eori.w	#0x100,d1
	move.w	d1,_vscroll_b.w
L_00750A:
	moveq	#0x0,d4
	move.w	_map_last_x.w,d3
	move.w	d2,_map_last_x.w
	tst.w	d0
	beq.s	L_007550
	bpl.s	L_007526
	eor.w	d3,d2
	andi.w	#0xfff0,d2
	beq.s	L_00753E
	moveq	#-1,d4
	bra.s	L_00753E
L_007526:
	eor.w	d3,d2
	andi.w	#0xf,d3
	beq.s	L_00753C
	andi.w	#0xfff0,d2
	beq.s	L_00753E
	moveq	#0xf,d2
	and.w	_map_scroll_x.w,d2
	beq.s	L_00753E
L_00753C:
	moveq	#0x1,d4
L_00753E:
	neg.w	d0
	add.w	_hscroll_a.w,d0
	andi.w	#0x1ff,d0
	move.w	d0,_hscroll_a.w
	move.w	d0,_hscroll_b.w
L_007550:
	move.w	d4,-(a7)
	movea.l	_map_tiles.w,a2
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.w	#0x8f02,(a0)
	moveq	#0x0,d4
	moveq	#0x0,d3
	tst.w	d5
	beq.w	L_0076A2
	bmi.s	L_007576
	move.w	#0xb0,d4
	moveq	#0x8,d3
L_007576:
	lea	_map_buf.w,a5
	movea.l	_map_blocks.w,a4
	movem.w	_map_scroll_x.w,d0-d1
	add.w	d4,d1
	lsr.w	#0x4,d0
	lsr.w	#0x3,d1
	move.w	d0,d2
	add.w	d1,d1
	adda.w	d1,a4
	adda.w	d3,a4
	mulu.w	#0x30,d1
	add.w	d1,d0
	adda.w	d0,a5
	add.w	d3,d3
	add.w	d3,d3
	add.w	_vscroll_a.w,d4
	add.w	d4,d3
	eori.w	#0x100,d4
	andi.w	#0x1f8,d4
	andi.w	#0x1f8,d3
	lsl.w	#0x4,d4
	lsl.w	#0x4,d3
	swap	d4
	move.l	#0x40000003,d5
	or.l	d4,d5
	swap	d3
	move.l	#0x40000003,d4
	or.l	d3,d4
	move.w	_hscroll_a.w,d6
	neg.w	d6
	andi.w	#0x1f0,d6
	lsr.w	#0x2,d6
	swap	d6
	clr.w	d6
	moveq	#0x14,d7
	moveq	#0xf,d0
	and.w	_hscroll_a.w,d0
	beq.s	L_0075E4
	addq.w	#0x1,d7
L_0075E4:
	moveq	#0xf,d0
	add.w	_hscroll_a.w,d0
	lsr.w	#0x4,d0
	beq.s	L_0075F8
	cmp.w	d7,d0
	bcc.s	L_0075F8
	sub.w	d0,d7
	swap	d7
	move.w	d0,d7
L_0075F8:
	subi.l	#0x10001,d7
	move.w	d7,d3
	move.l	d5,d0
	or.l	d6,d0
	move.l	d0,(a0)
L_007606:
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	dbra	d3,L_007606
	move.l	d7,d3
	bmi.s	L_00762E
	move.l	d5,(a0)
	swap	d3
L_00761E:
	moveq	#0x0,d0
	move.b	(a5)+,d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	dbra	d3,L_00761E
L_00762E:
	moveq	#0x0,d3
	move.l	d4,d0
	or.l	d6,d0
	move.l	d0,(a0)
	move.w	(a4)+,d0
	bne.s	L_007650
L_00763A:
	move.l	d3,(a1)
	dbra	d7,L_00763A
	tst.l	d7
	bmi.s	L_0076A2
	swap	d7
	move.l	d4,(a0)
L_007648:
	move.l	d3,(a1)
	dbra	d7,L_007648
	bra.s	L_0076A2
L_007650:
	lea	-0x2(a4,d0.w),a3
	tst.w	d2
	beq.s	L_007678
L_007658:
	move.w	(a3)+,d0
	bpl.s	L_007674
	add.w	d0,d2
	bgt.s	L_007658
L_007660:
	addq.w	#0x1,d2
	bgt.s	L_007678
	move.l	d3,(a1)
	dbra	d7,L_007660
	tst.l	d7
	bmi.s	L_0076A2
	swap	d7
	move.l	d4,(a0)
	bra.s	L_007660
L_007674:
	subq.w	#0x1,d2
	bne.s	L_007658
L_007678:
	move.w	(a3)+,d0
	bpl.s	L_007690
L_00767C:
	addq.w	#0x1,d0
	bgt.s	L_007678
	move.l	d3,(a1)
	dbra	d7,L_00767C
	tst.l	d7
	bmi.s	L_0076A2
	swap	d7
	move.l	d4,(a0)
	bra.s	L_00767C
L_007690:
	move.l	0(a2,d0.w),(a1)
	dbra	d7,L_007678
	tst.l	d7
	bmi.s	L_0076A2
	swap	d7
	move.l	d4,(a0)
	bra.s	L_007678
L_0076A2:
	moveq	#0x0,d4
	tst.w	(a7)+
	beq.w	L_0077C4
	bmi.s	L_0076B0
	move.w	#0x140,d4
L_0076B0:
	lea	_map_buf.w,a5
	movea.l	_map_blocks.w,a4
	movem.w	_map_scroll_x.w,d0-d1
	add.w	d4,d0
	lsr.w	#0x4,d0
	lsr.w	#0x3,d1
	move.w	d0,d2
	add.w	d1,d1
	adda.w	d1,a4
	mulu.w	#0x30,d1
	add.w	d1,d0
	adda.w	d0,a5
	sub.w	_hscroll_a.w,d4
	andi.w	#0x1f0,d4
	lsr.w	#0x2,d4
	swap	d4
	move.l	#0x40000003,d5
	or.l	d4,d5
	move.l	#0x800000,d3
	move.w	_vscroll_b.w,d6
	andi.w	#0x1f8,d6
	lsl.w	#0x4,d6
	swap	d6
	clr.w	d6
	or.l	d5,d6
	moveq	#0x16,d7
	moveq	#0x7,d0
	and.w	_vscroll_b.w,d0
	beq.s	L_007708
	addq.w	#0x1,d7
L_007708:
	move.w	#0x207,d0
	sub.w	_vscroll_b.w,d0
	lsr.w	#0x3,d0
	cmp.w	d7,d0
	bcc.s	L_00771C
	sub.w	d0,d7
	swap	d7
	move.w	d0,d7
L_00771C:
	subi.l	#0x10001,d7
	move.w	#0x60,d4
L_007726:
	move.l	d6,(a0)
	moveq	#0x0,d0
	move.b	(a5),d0
	add.w	d0,d0
	add.w	d0,d0
	move.l	0(a2,d0.w),(a1)
	add.l	d3,d6
	adda.w	d4,a5
	dbra	d7,L_007726
	tst.l	d7
	bmi.s	L_007746
	swap	d7
	move.l	d5,d6
	bra.s	L_007726
L_007746:
	move.w	_vscroll_a.w,d6
	andi.w	#0x1f8,d6
	lsl.w	#0x4,d6
	swap	d6
	clr.w	d6
	or.l	d5,d6
	moveq	#0x1a,d7
	moveq	#0x7,d0
	and.w	_vscroll_a.w,d0
	beq.s	L_007762
	addq.w	#0x1,d7
L_007762:
	move.w	#0x207,d0
	sub.w	_vscroll_a.w,d0
	lsr.w	#0x3,d0
	cmp.w	d7,d0
	bcc.s	L_007776
	sub.w	d0,d7
	swap	d7
	move.w	d0,d7
L_007776:
	subi.l	#0x10001,d7
	suba.l	a5,a5
	cmpi.w	#0x30,d2
	bhi.s	L_0077C6
L_007784:
	move.l	d6,(a0)
	move.w	(a4)+,d0
	bne.s	L_00778E
	move.l	a5,(a1)
	bra.s	L_0077B6
L_00778E:
	lea	-0x2(a4,d0.w),a3
	move.w	d2,d4
	beq.s	L_0077AA
L_007796:
	move.w	(a3)+,d0
	bpl.s	L_0077A6
	add.w	d0,d4
	bgt.s	L_007796
	addq.w	#0x1,d4
	bgt.s	L_0077AA
	move.l	a5,(a1)
	bra.s	L_0077B6
L_0077A6:
	subq.w	#0x1,d4
	bne.s	L_007796
L_0077AA:
	move.w	(a3)+,d0
	bpl.s	L_0077B2
	move.l	a5,(a1)
	bra.s	L_0077B6
L_0077B2:
	move.l	0(a2,d0.w),(a1)
L_0077B6:
	add.l	d3,d6
	dbra	d7,L_007784
	move.l	d5,d6
	swap	d7
	tst.w	d7
	bpl.s	L_007784
L_0077C4:
	rts
L_0077C6:
	neg.w	d2
	addi.w	#0x5f,d2
	adda.w	#0xc8,a4
L_0077D0:
	move.l	d6,(a0)
	move.w	(a4)+,d0
	bne.s	L_0077DA
	move.l	a5,(a1)
	bra.s	L_007802
L_0077DA:
	lea	-0x2(a4,d0.w),a3
	move.w	d2,d4
	beq.s	L_0077F6
L_0077E2:
	move.w	-(a3),d0
	bpl.s	L_0077F2
	add.w	d0,d4
	bgt.s	L_0077E2
	addq.w	#0x1,d4
	bgt.s	L_0077F6
	move.l	a5,(a1)
	bra.s	L_007802
L_0077F2:
	subq.w	#0x1,d4
	bne.s	L_0077E2
L_0077F6:
	move.w	-(a3),d0
	bpl.s	L_0077FE
	move.l	a5,(a1)
	bra.s	L_007802
L_0077FE:
	move.l	0(a2,d0.w),(a1)
L_007802:
	add.l	d3,d6
	dbra	d7,L_0077D0
	move.l	d5,d6
	swap	d7
	tst.w	d7
	bpl.s	L_0077D0
	rts
; cell_priority_at (007812): Screen x d0, y d1 (x clamped to 0-319): d2 = 0x8000 unless the plane A cell
; there has priority.
cell_priority_at:
	cmpi.w	#0x140,d0
	bcs.s	L_007822
	bge.s	L_00781E
	moveq	#0x0,d0
	bra.s	L_007822
L_00781E:
	move.w	#0x13f,d0
L_007822:
	sub.w	_draw_hscroll.w,d0
	andi.w	#0x1ff,d0
	add.w	_draw_vscroll.w,d1
	andi.w	#0x1ff,d1
	lsr.w	#0x3,d0
	add.w	d0,d0
	moveq	#-8,d2
	and.w	d1,d2
	lsl.w	#0x4,d2
	add.w	d0,d2
	swap	d2
	move.w	#0x3,d2
	lea	0xc00004.l,a0
	move.l	d2,(a0)
	move.w	-(a0),d2
	not.w	d2
	andi.w	#0x8000,d2
	rts
; plane_cell_at (007856): Screen x d3, y d4 (x clamped to 0-319): d2 = the plane A cell there; a0 = VDP
; data port, so further reads return the next cells.
plane_cell_at:
	cmpi.w	#0x140,d3
	bcs.s	L_007866
	bge.s	L_007862
	moveq	#0x0,d3
	bra.s	L_007866
L_007862:
	move.w	#0x13f,d3
L_007866:
	sub.w	_draw_hscroll.w,d3
	andi.w	#0x1ff,d3
	add.w	_draw_vscroll.w,d4
	andi.w	#0x1ff,d4
	lsr.w	#0x3,d3
	add.w	d3,d3
	moveq	#-8,d2
	and.w	d4,d2
	lsl.w	#0x4,d2
	add.w	d3,d2
	swap	d2
	move.w	#0x3,d2
	lea	0xc00004.l,a0
	move.l	d2,(a0)
	move.w	-(a0),d2
	rts
; _InitSceneryScripts (007894): C: InitSceneryScripts(map): set up to 16 animated scenery scripts of map
; n (script table ROM 0x15300A, frame set pointers ROM 0x1536E8; set 0 picks tiles by mission variant
; from ROM 0x1D5826, set 0xC4 unpacks them from ROM 0x1D886E into _script_buf), then the two backdrop
; animations from _scenery_data: palette cycling (anim1) and a 4-frame tile animation (anim2).
_InitSceneryScripts:
	move.w	0x4(a7),d0
	movem.l	d3-d7/a2-a6,-(a7)
	lea	_scenery_scripts.w,a6
	add.w	d0,d0
	ble.w	L_00795A
	lea	0x15300a.l,a5
	movea.l	a5,a4
	adda.w	-0x2(a5,d0.w),a4
	moveq	#0xf,d7
	lea	0x1536e8.l,a2
	moveq	#0x0,d2
L_0078BC:
	move.w	(a4)+,d0
	beq.w	L_00795A
	lea	0(a5,d0.w),a3
	move.b	(a3)+,d2
	move.l	0(a2,d2.w),0xa(a6)
	moveq	#0x0,d0
	move.w	_cur_mission.l,d0
	lea	0x1d5826.l,a0
	cmpi.b	#0x0,d2
	beq.s	L_00791C
	cmpi.b	#0xc4,d2
	bne.s	L_00792C
	divu.w	#0x3,d0
	ext.l	d0
	lea	0x1d886e.l,a0
	divu.w	#0x3,d0
	swap	d0
	add.w	d0,d0
	adda.w	0(a0,d0.w),a0
	movem.l	d2/a2-a3,-(a7)
	movea.l	a0,a1
	moveq	#0x0,d0
	move.w	(a1)+,d0
	lea	_script_buf.w,a2
	move.l	a2,0xa(a6)
	bsr.w	unpack
	movem.l	(a7)+,d2/a2-a3
	bra.s	L_00792C
L_00791C:
	divu.w	#0x3,d0
	swap	d0
	add.w	d0,d0
	adda.w	0(a0,d0.w),a0
	move.l	a0,0xa(a6)
L_00792C:
	move.l	a3,0x6(a6)
	move.l	a3,0x2(a6)
	lsr.b	#0x1,d2
	move.w	d2,0xe(a6)
	movea.l	_scenery_data.w,a1
	move.w	0xe(a6),d0
	move.w	0(a1,d0.w),d0
	beq.w	L_0078BC
	move.w	d0,0xe(a6)
	move.w	#0x1,(a6)
	adda.w	#0x10,a6
	dbra	d7,L_0078BC
L_00795A:
	clr.w	(a6)
	clr.w	_anim1_frame.w
	movea.l	_scenery_data.w,a0
	move.w	0x70(a0),d0
	beq.s	L_007986
	move.l	0(a0,d0.w),_anim1_pal.w
	move.w	0x72(a0),d0
	beq.s	L_007986
	move.l	0(a0,d0.w),_anim1_pal2.w
	bsr.w	anim1_step
	clr.w	_anim1_time.w
	bra.s	L_00798A
L_007986:
	st.b	_anim1_frame.w
L_00798A:
	clr.w	_anim2_frame.w
	lea	_anim2_data.w,a2
	movea.l	_scenery_data.w,a0
	move.w	0x34(a0),d0
	beq.s	L_0079C8
	adda.w	d0,a0
	moveq	#0x1,d2
L_0079A0:
	move.l	(a0)+,d0
	swap	d0
	ori.l	#0x804000,d0
	move.l	d0,(a2)+
	dbra	d2,L_0079A0
	bsr.w	_ResetDmaQueue
	bsr.w	anim2_step
	bsr.w	dma_queue_add
	bsr.w	flush_dma
	move.w	#0xa,_anim2_time.w
	bra.s	L_0079CC
L_0079C8:
	st.b	_anim2_frame.w
L_0079CC:
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _AnimateBackdrop (0079D2): C: AnimateBackdrop(): every 20 ticks, the next frame of anim1 and anim2.
_AnimateBackdrop:
	moveq	#0x14,d1
	move.w	_anim_ticks.w,d0
	sub.w	_anim1_time.w,d0
	cmp.w	d1,d0
	bcc.s	anim1_step
	move.w	_anim_ticks.w,d0
	sub.w	_anim2_time.w,d0
	cmp.w	d1,d0
	bcc.s	anim2_step
	rts
; anim2_step (0079EE): Next frame (of 4) of the backdrop tile animation (ROM 0x1D3738): 2 blocks of 0x40
; words queued for DMA.
anim2_step:
	add.w	d1,_anim2_time.w
	move.w	_anim2_frame.w,d0
	bmi.s	L_007A2A
	move.l	a2,-(a7)
	move.l	a3,-(a7)
	addq.w	#0x2,d0
	andi.w	#0x6,d0
	move.w	d0,_anim2_frame.w
	lea	_anim2_data.w,a3
	lea	0x1d3738.l,a1
	adda.w	0(a1,d0.w),a1
	moveq	#0x40,d2
	move.l	(a3)+,d1
	bsr.w	dma_queue_add
	adda.w	#0x80,a1
	move.l	(a3)+,d1
	bsr.w	dma_queue_add
	movea.l	(a7)+,a3
	movea.l	(a7)+,a2
L_007A2A:
	rts
; anim1_step (007A2C): Next frame (of 3) of the backdrop palette cycling: two 32-word colour sets (ROM
; 0x1D55C8, 0x1D5694) written to CRAM at _anim1_pal, _anim1_pal2.
anim1_step:
	add.w	d1,_anim1_time.w
	move.w	_anim1_frame.w,d0
	bmi.s	L_007A9C
	move.l	a2,-(a7)
	addq.w	#0x2,d0
	cmpi.w	#0x6,d0
	bcs.s	L_007A42
	moveq	#0x0,d0
L_007A42:
	move.w	d0,_anim1_frame.w
	bset.b	#0x7,_vbl_refresh.w
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.w	#0x8f02,(a0)
	lea	0x1d55c8.l,a2
	move.l	_anim1_pal.w,(a0)
	bsr.s	write_vdp_16l
	lea	0x1d5694.l,a2
	move.l	_anim1_pal2.w,(a0)
	bsr.s	write_vdp_16l
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_007A9A
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_007A96
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_007A96:
	movem.l	(a7)+,d0-d7/a0-a6
L_007A9A:
	movea.l	(a7)+,a2
L_007A9C:
	rts
; write_vdp_16l (007A9E): Write the 16 longs at a2 + (a2 + d0) to the VDP data port.
write_vdp_16l:
	adda.w	0(a2,d0.w),a2
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	move.l	(a2)+,(a1)
	rts
; _AdvanceScenery (007AC4): C: AdvanceScenery(dt): count down each scenery script by dt; when one
; expires, write its next frame's tiles to the VRAM blocks listed in _scenery_data (a negative frame
; loops to the start) and wait 20 ticks x its delay byte. At most one script is redrawn per call; others
; due wait one more tick.
_AdvanceScenery:
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x0,d7
	lea	_scenery_scripts.w,a6
	move.w	(a6),d0
	beq.w	L_007B82
L_007AD4:
	sub.w	0x2c(a7),d0
	bhi.w	L_007B76
	tst.l	d7
	bmi.w	L_007B88
	movea.l	0x2(a6),a5
	moveq	#0x0,d0
	move.b	(a5)+,d0
	bpl.s	L_007AF2
	movea.l	0x6(a6),a5
	move.b	(a5)+,d0
L_007AF2:
	movea.l	0xa(a6),a4
	movea.l	_scenery_data.w,a3
	adda.w	0xe(a6),a3
	move.l	(a4)+,d6
	move.w	(a4)+,d7
	add.w	d0,d0
	adda.w	0(a4,d0.w),a4
	bset.b	#0x7,_vbl_refresh.w
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.w	#0x8f02,(a0)
L_007B1C:
	move.l	(a3)+,(a0)
	move.w	d6,d5
L_007B20:
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	move.l	(a4)+,(a1)
	dbra	d5,L_007B20
	dbra	d7,L_007B1C
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_007B60
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_007B5C
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_007B5C:
	movem.l	(a7)+,d0-d7/a0-a6
L_007B60:
	moveq	#-1,d7
	moveq	#0x0,d0
	move.b	(a5)+,d0
	move.l	a5,0x2(a6)
	move.w	d0,d1
	add.w	d0,d0
	add.w	d0,d0
	add.w	d1,d0
	add.w	d0,d0
	add.w	d0,d0
L_007B76:
	move.w	d0,(a6)
	adda.w	#0x10,a6
	move.w	(a6),d0
	bne.w	L_007AD4
L_007B82:
	movem.l	(a7)+,d3-d7/a2-a6
	rts
L_007B88:
	moveq	#0x1,d0
	bra.s	L_007B76
; init_mission_panel (007B8C): Mission HUD: window plane at the bottom (from row 22), 4 agent portraits
; of 9 x 3 cells and the 4-cell panel into _tile_buf, DMA'd to the window; clear VRAM 0xBA80 and 0xED80
; to colour 15, init the 4 scanner blocks (panel.s load_panel_tiles), empty _panel_slots, clear the message
; state, and write the 30 message cells.
init_mission_panel:
	move.w	#0x833c,_vdp_window.w
	bsr.w	_RefreshVdp
	bsr.w	window_fill_1
	move.w	#0x9296,0xc00004.l
	lea	_tile_buf.l,a0
	move.w	#0x8700,d0
	bsr.w	put_cells_9x3
	bsr.w	put_cells_9x3
	addq.w	#0x8,a0
	bsr.w	put_cells_9x3
	bsr.w	put_cells_9x3
	lea	_tile_buf+0x24.l,a0
	move.w	#0x85d4,d0
	moveq	#0x3,d1
	bsr.w	put_cells_nx3
	lea	_tile_buf.l,a1
	move.l	#0x837b00,d1
	moveq	#0x28,d2
	moveq	#0x2,d6
	move.w	#0x80,d5
	bsr.w	dma_plane_rows
	moveq	#-1,d0
	move.l	#0x7a800002,d1
	move.w	#0xc0,d2
	bsr.w	vdp_fill
	clr.b	_scanner_busy.w
	lea	0xc00004.l,a0
	move.w	#0x700,d1
	moveq	#0x3,d4
L_007C06:
	bsr.w	load_panel_tiles
	dbra	d4,L_007C06
	lea	_panel_slots.w,a0
	moveq	#-1,d0
	moveq	#0x7,d1
L_007C16:
	move.l	d0,(a0)+
	dbra	d1,L_007C16
	clr.w	_panel_phase.w
	clr.w	_hud_msg.l
	clr.w	_msg_time.l
	clr.l	_message_last.l
	clr.b	_message_dirty.w
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0x7c8a0003,(a0)
	subq.w	#0x4,a0
	moveq	#0x1d,d1
	move.w	#0x876c,d0
L_007C4E:
	move.w	d0,(a0)
	addq.w	#0x1,d0
	dbra	d1,L_007C4E
	moveq	#-1,d0
	move.l	#0x6d800003,d1
	move.w	#0x1e0,d2
	bsr.w	vdp_fill
	rts
; put_cells_9x3 (007C68): Write 9 columns of 3 cells at a0 (buffer rows 80 bytes apart) with consecutive
; tiles from d0.
put_cells_9x3:
	moveq	#0x8,d1
; put_cells_nx3 (007C6A): put_cells_9x3 for d1 + 1 columns.
put_cells_nx3:
	move.w	d0,(a0)+
	addq.w	#0x1,d0
	move.w	d0,0x4e(a0)
	addq.w	#0x1,d0
	move.w	d0,0x9e(a0)
	addq.w	#0x1,d0
	dbra	d1,put_cells_nx3
	rts
