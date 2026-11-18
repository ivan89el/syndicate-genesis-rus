	.include	"hw.inc"
	.text
	.globl	copy_rect_add
	.globl	init_screen
	.globl	_SetScroll
	.globl	_ScrollToward
	.globl	_ScrollUpdate
	.globl	vblank_vdp_work
	.globl	scroll_step_ntsc
	.globl	scroll_step_pal
; copy_rect_add (006CB4): Copy d3 x d4 cells from a1 to a0 at cell x d1, row d2 (40-cell buffers) adding
; d0 to each.
copy_rect_add:
	mulu.w	#0x28,d2
	add.w	d2,d1
	add.w	d1,d1
	adda.w	d1,a0
	adda.w	d1,a1
	subq.w	#0x1,d3
	subq.w	#0x1,d4
L_006CC4:
	move.w	d3,d2
	movea.l	a0,a2
	movea.l	a1,a3
L_006CCA:
	move.w	(a3)+,d1
	add.w	d0,d1
	move.w	d1,(a2)+
	dbra	d2,L_006CCA
	adda.w	#0x50,a0
	adda.w	#0x50,a1
	dbra	d4,L_006CC4
	rts
; init_screen (006CE2): New screen: VRAM allocation from tile 2, blank_display, wait for VBlank,
; set_plane_size d0, shadow/highlight off, tiles 0 and 1, scrolls 0, plane A 0xC000 / B 0xE000, window
; 0xE000 (0xF000 when d0), clear both planes in VRAM, clear _tile_buf, window_fill_1, palettes from ROM
; 0x1C0750, text_reset.
init_screen:
	move.w	d0,-(a7)
	bsr.w	vram_alloc_reset
	bsr.w	blank_display
	bsr.w	_WaitVBlankAll
	move.w	(a7),d0
	bsr.w	set_plane_size
	bsr.w	_ShadowOff
	moveq	#0x0,d0
	move.l	#0x40000000,d1
	moveq	#0x10,d2
	bsr.w	vdp_fill
	moveq	#-1,d0
	move.l	#0x40200000,d1
	moveq	#0x10,d2
	bsr.w	vdp_fill
	clr.l	_hscroll_a.w
	clr.l	_vscroll_a.w
	move.w	#0x8230,_vdp_planes.w
	move.w	#0x8407,_vdp_planes+2.w
	move.w	#0x9299,0xc00004.l
	move.w	#0x8338,_vdp_window.w
	tst.w	(a7)+
	beq.s	L_006D42
	move.w	#0x833c,_vdp_window.w
L_006D42:
	move.w	#0x0,_plane_a_attr.w
	move.w	#0x2000,_plane_b_attr.w
	bsr.w	_RefreshVdp
	moveq	#0x0,d0
	move.l	#0x40000003,d1
	move.w	#0x1000,d2
	bsr.w	vdp_fill
	moveq	#0x0,d0
	move.l	#0x60000003,d1
	move.w	#0x1000,d2
	bsr.w	vdp_fill
	moveq	#0x0,d0
	bsr.w	clear_plane_buf
	bsr.w	window_fill_1
	lea	0x1c0750.l,a0
	lea	_pal_src.w,a1
	moveq	#0x20,d0
	moveq	#0x3,d1
L_006D8A:
	move.l	a0,(a1)+
	adda.w	d0,a0
	dbra	d1,L_006D8A
	bra.w	text_reset
; _SetScroll (006D96): C: SetScroll(x, y): jump the view to cell x, y (even, within _scroll_min/max) and
; redraw the map.
_SetScroll:
	move.w	0x4(a7),d0
	bpl.s	L_006D9E
	moveq	#0x0,d0
L_006D9E:
	move.w	0x6(a7),d1
	bpl.s	L_006DA6
	moveq	#0x0,d1
L_006DA6:
	movem.l	d3-d7/a2-a6,-(a7)
	andi.w	#0xfe,d0
	andi.w	#0xfe,d1
	cmp.w	_scroll_min_x.l,d0
	bge.s	L_006DC0
	move.w	_scroll_min_x.l,d0
L_006DC0:
	cmp.w	_scroll_max_x.l,d0
	ble.s	L_006DCE
	move.w	_scroll_max_x.l,d0
L_006DCE:
	cmp.w	_scroll_min_y.l,d1
	bge.s	L_006DDC
	move.w	_scroll_min_y.l,d1
L_006DDC:
	cmp.w	_scroll_max_y.l,d1
	ble.s	L_006DEA
	move.w	_scroll_max_y.l,d1
L_006DEA:
	move.w	d0,_view_cell_x.l
	move.w	d1,_view_cell_y.l
	lsl.w	#0x3,d0
	lsl.w	#0x2,d1
	movem.w	d0-d1,_map_scroll_x.w
	movem.w	d0-d1,_cam_x.w
	movem.w	d0-d1,_view_org_x.w
	clr.w	_scroll_on.w
	bsr.w	draw_map
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ScrollToward (006E1A): C: ScrollToward(x, y, smooth): move the camera towards x, y (within
; _cam_min/max) by at most 14 x 7 pixels (28 x 14 when smooth). Smooth steps are spread over the next
; frames by the VBlank work; otherwise the map is scrolled now.
_ScrollToward:
	move.w	0x4(a7),d0
	bpl.s	L_006E22
	moveq	#0x0,d0
L_006E22:
	move.w	0x6(a7),d1
	bpl.s	L_006E2A
	moveq	#0x0,d1
L_006E2A:
	cmp.w	_cam_min_x.w,d0
	bge.s	L_006E34
	move.w	_cam_min_x.w,d0
L_006E34:
	cmp.w	_cam_max_x.w,d0
	ble.s	L_006E3E
	move.w	_cam_max_x.w,d0
L_006E3E:
	cmp.w	_cam_min_y.w,d1
	bge.s	L_006E48
	move.w	_cam_min_y.w,d1
L_006E48:
	cmp.w	_cam_max_y.w,d1
	ble.s	L_006E52
	move.w	_cam_max_y.w,d1
L_006E52:
	sub.w	_cam_x.w,d0
	sub.w	_cam_y.w,d1
	moveq	#0x7,d2
	tst.w	0x8(a7)
	beq.s	L_006E64
	add.w	d2,d2
L_006E64:
	ext.l	d1
	bpl.s	L_006E6A
	neg.w	d1
L_006E6A:
	cmp.w	d2,d1
	bls.s	L_006E76
	move.w	#0x7,d1
	bset	#0x1f,d2
L_006E76:
	tst.l	d1
	bpl.s	L_006E7C
	neg.w	d1
L_006E7C:
	add.w	d2,d2
	ext.l	d0
	bpl.s	L_006E84
	neg.w	d0
L_006E84:
	cmp.w	d2,d0
	bls.s	L_006E90
	move.w	#0xe,d0
	bset	#0x1f,d2
L_006E90:
	tst.l	d0
	bpl.s	L_006E96
	neg.w	d0
L_006E96:
	swap	d2
	tst.w	0x8(a7)
	sne.b	_scroll_on.w
	beq.s	L_006EBC
	tst.w	d2
	bne.s	L_006EBC
	movem.w	d0-d2,_scroll_step.w
	move.l	_cam_x.w,_view_org_x.w
	add.w	d0,_cam_x.w
	add.w	d1,_cam_y.w
	bra.s	L_006EFE
L_006EBC:
	clr.b	_scroll_moved.w
	move.w	d2,_scroll_busy.w
	add.w	d0,_cam_x.w
	add.w	d1,_cam_y.w
	move.l	_cam_x.w,_view_org_x.w
	movem.l	d3-d7/a2-a6,-(a7)
	clr.b	_vbl_refresh.w
	st.b	_vdp_busy.w
	bsr.w	scroll_map
	clr.b	_vdp_busy.w
	movem.l	(a7)+,d3-d7/a2-a6
	clr.l	_scroll_step.w
	clr.l	_scroll_delta.w
	move.w	_hscroll_a.w,_draw_hscroll.w
	move.w	_vscroll_a.w,_draw_vscroll.w
L_006EFE:
	movem.w	_cam_x.w,d0-d1
	lsr.w	#0x4,d0
	lsr.w	#0x3,d1
	add.w	d0,d0
	add.w	d1,d1
	move.w	d0,_view_cell_x.l
	move.w	d1,_view_cell_y.l
	rts
; _ScrollUpdate (006F1A): C: ScrollUpdate(): end of a mission frame: swap the draw buffers
; (_draw_buf_ofs, the _agent_draw record sets 0xCDD6 / 0xCE46), copy the sprite list to _vram_queue for
; the VBlank DMA and start the pending smooth scroll.
_ScrollUpdate:
	clr.b	_vbl_refresh.w
	tst.b	_scroll_on.w
	beq.w	L_006FD8
	moveq	#0x0,d0
	move.w	#0xcdd6,d1
	move.w	#0xce46,d2
	tst.w	_draw_buf_ofs.w
	bne.s	L_006F3A
	moveq	#0x70,d0
	exg.l	d1,d2
L_006F3A:
	movem.w	d0-d2,_draw_buf_ofs.w
	move.w	_fixed_sprite_len.w,_scroll_sprite_len.w
	movem.w	_scroll_step.w,d0-d1
	neg.w	d0
	add.w	_hscroll_a.w,d0
	andi.w	#0x1ff,d0
	add.w	_vscroll_a.w,d1
	andi.w	#0x1ff,d1
	movem.w	d0-d1,_draw_hscroll.w
	move.l	_cam_x.w,_scroll_prev.w
	move.l	_scroll_step.w,_scroll_pending.w
	sne.b	_scroll_moved.w
	lea	_sprite_len.w,a0
	lea	_vram_queue.w,a1
	move.w	(a0)+,d0
	move.w	d0,(a1)+
	lsr.w	#0x4,d0
	cmpi.w	#0x27,d0
	bls.s	L_006F8A
	moveq	#0x27,d0
L_006F8A:
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	move.l	(a0)+,(a1)+
	dbra	d0,L_006F8A
	movem.l	d3-d7/a2-a6,-(a7)
	tst.b	_is_pal.w
	bne.s	L_006FBC
	moveq	#0x3,d0
	bsr.w	step_agent_sprites
	movem.w	_scroll_pending.w,d1-d2
	tst.b	_scroll_moved.w
	beq.s	L_006FE4
	bsr.w	scroll_step_ntsc
	movem.l	(a7)+,d3-d7/a2-a6
	rts
L_006FBC:
	moveq	#0x2,d0
	bsr.w	step_agent_sprites
	movem.w	_scroll_pending.w,d1-d2
	tst.b	_scroll_moved.w
	beq.s	L_006FE4
	bsr.w	scroll_step_pal
	movem.l	(a7)+,d3-d7/a2-a6
	rts
L_006FD8:
	lea	_vram_queue.w,a1
	clr.w	(a1)+
	clr.l	(a1)+
	clr.l	(a1)+
	rts
L_006FE4:
	subq.w	#0x1,d0
	move.w	d0,_scroll_frames.w
	move.b	#0x1,_vbl_refresh.w
	clr.b	_vdp_busy.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; vdp_work_skip (006FFA): No smooth scroll in progress.
vdp_work_skip:
	clr.b	_vbl_refresh.w
	clr.b	_vdp_busy.w
	rts
; vdp_work_last (007004): Last smooth scroll step: apply the remainder to the agents' sprites and the
; map.
vdp_work_last:
	bsr.w	finish_agent_sprites
	st.b	_scroll_frames.w
	movem.w	_scroll_prev.w,d1-d2
	sub.w	_map_scroll_x.w,d1
	sub.w	_map_scroll_y.w,d2
	movem.w	d1-d2,_scroll_delta.w
	bsr.w	shift_queued_sprites
	movem.w	_scroll_delta.w,d0-d1
	bsr.w	scroll_map
	move.b	#0x1,_vbl_refresh.w
	clr.b	_vdp_busy.w
	rts
; vblank_vdp_work (00703A): Per-frame VDP work (from VBlank or the frame loops): when a frame is ready
; (_vbl_refresh) and the VDP is free, write the VDP registers and scrolls, DMA the queued sprite list,
; then do one smooth scroll step.
vblank_vdp_work:
	tst.b	_vbl_refresh.w
	beq.s	L_00709E
	tst.b	_vdp_busy.w
	bne.s	L_00709E
	st.b	_vdp_busy.w
	bsr.w	_RefreshVdp
	lea	_vram_queue.w,a1
	bsr.w	dma_sprite_list
	move.w	_scroll_frames.w,d0
	bmi.s	vdp_work_skip
	beq.s	vdp_work_last
	bsr.w	step_agent_sprites
	tst.b	_scroll_moved.w
	beq.s	vdp_work_done
	movem.w	_scroll_pending.w,d1-d2
	tst.b	_is_pal.w
	bne.s	scroll_step_pal
; scroll_step_ntsc (007074): One smooth scroll step of 4 (NTSC): a quarter of the pending scroll for the
; sprites and the map.
scroll_step_ntsc:
	add.w	d0,d1
	add.w	d0,d2
	asr.w	#0x2,d1
	asr.w	#0x2,d2
	movem.w	d1-d2,_scroll_delta.w
	subq.w	#0x1,d0
	move.w	d0,_scroll_frames.w
	bsr.s	shift_queued_sprites
	movem.w	_scroll_delta.w,d0-d1
	bsr.w	scroll_map
	move.b	#0x1,_vbl_refresh.w
	clr.b	_vdp_busy.w
L_00709E:
	rts
; vdp_work_done (0070A0): Count the step; frame done.
vdp_work_done:
	subq.w	#0x1,d0
	move.w	d0,_scroll_frames.w
	move.b	#0x1,_vbl_refresh.w
	clr.b	_vdp_busy.w
	rts
; scroll_step_pal (0070B2): One smooth scroll step of 3 (PAL): a third of the pending scroll for the
; sprites and the map.
scroll_step_pal:
	tst.w	d1
	bmi.s	L_0070BE
	ext.l	d1
	divu.w	#0x3,d1
	bra.s	L_0070C8
L_0070BE:
	neg.w	d1
	ext.l	d1
	divu.w	#0x3,d1
	neg.w	d1
L_0070C8:
	tst.w	d2
	bmi.s	L_0070D4
	ext.l	d2
	divu.w	#0x3,d2
	bra.s	L_0070DE
L_0070D4:
	neg.w	d2
	ext.l	d2
	divu.w	#0x3,d2
	neg.w	d2
L_0070DE:
	movem.w	d1-d2,_scroll_delta.w
	subq.w	#0x1,d0
	move.w	d0,_scroll_frames.w
	bsr.s	shift_queued_sprites
	movem.w	_scroll_delta.w,d0-d1
	bsr.w	scroll_map
	move.b	#0x1,_vbl_refresh.w
	clr.b	_vdp_busy.w
	rts
	.byte	0x4c,0xb8,0x00,0x06,0xcd,0xc0
