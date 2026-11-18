	.include	"hw.inc"
	.text
	.globl	c_start
	.globl	__exit
	.globl	_ClearBootVars
	.globl	_putchx
	.globl	boot_main
	.globl	pad_axes
	.globl	dev_break
	.globl	hblank_vector
	.globl	vblank_vector
	.globl	exception_rte
	.globl	vdp_init
	.globl	_WaitFrame
	.globl	vdp_pal_wait_vcount
	.globl	fade_to_black
	.globl	wait_vcount
	.globl	palette_dim_step
	.globl	_ShadowOn
	.globl	_ShadowOff
	.globl	set_plane_size
	.globl	_RefreshVdp
	.globl	clear_plane_buf
	.globl	fill_plane_buf
	.globl	window_fill_1
	.globl	window_fill_0
	.globl	upload_plane
	.globl	upload_plane_rows
	.globl	dma_plane_rows
	.globl	plane_add_by_palette
	.globl	plane_add_from_tile
	.globl	plane_add_from_tile_at
	.globl	buf_cell_offset
	.globl	plane_cell_offset
	.globl	apply_palettes
	.globl	upload_palette
	.globl	apply_palette_line
	.globl	set_palette_line
	.globl	read_cram
	.globl	blank_display
	.globl	clear_cram_tiles
	.globl	fade_in
	.globl	fade_in_step
	.globl	fade_out
	.globl	fade_out_step
	.globl	half_bright
	.globl	vram_alloc_reset
	.globl	vram_alloc
	.globl	dma_to_tile
	.globl	dma_vram
	.globl	_ResetDmaQueue
	.globl	dma_queue_add
	.globl	flush_dma
	.globl	vdp_fill
	.globl	_WaitDmaClear
	.globl	_WaitVBlankAll
	.globl	_WaitVBlank
	.globl	_FrameEnd
	.globl	pal_wait_vcount
	.globl	vblank_handler
	.globl	hblank_handler
	.globl	pad_init
	.globl	_LatchPadState
	.globl	read_pads
	.globl	wait_or_start
	.globl	wait_ticks
	.globl	begin_sprites
	.globl	_ResetSprites
	.globl	_LinkSprites
	.globl	end_sprites
	.globl	dma_sprite_list
	.globl	queue_sprite
	.globl	queue_sprite_hw
	.globl	queue_sprite_bottom
	.globl	queue_sprite_yflip_bottom
	.globl	queue_sprite_yflip
	.globl	queue_sprite_lim
	.globl	queue_sprite_hw_lim
	.globl	queue_sprite_bottom_lim
	.globl	queue_sprite_yflip_bottom_lim
	.globl	queue_sprite_yflip_lim
	.globl	text_reset
	.globl	load_font
	.globl	text_color
	.globl	text_flags
	.globl	text_at_bytes
	.globl	text_at
	.globl	print
	.globl	print_wrap
	.globl	font_table
	.globl	putch
	.globl	put_char_1x1
	.globl	put_char_2x1
	.globl	put_char_2x2
	.globl	put_char_bitmap
	.globl	text_cursor
	.globl	fill_rect
	.globl	unpack
	.globl	unpack_to_vram
	.globl	vram_put_byte
	.globl	clip_line
	.globl	clip_end
	.globl	line_bitmap
; c_start (0037EC): C start-up (called from hw_start via main_entry): clear the boot variables, ldftraps,
; clear RAM from _ram_start up to the stack, save the stack in _exit_sp and run _GameFlow; __exit
; returns here.
c_start:
	bsr.w	_ClearBootVars
	move.l	#_boot_vars,_boot_ptr.l
	move.l	#0x2,_boot_val.l
	jsr	ldftraps
	lea	_ram_start.l,a0
	move.l	a7,d1
	sub.l	a0,d1
	lsr.w	#0x2,d1
	subq.w	#0x1,d1
	moveq	#0x0,d0
L_00381A:
	move.l	d0,(a0)+
	dbra	d1,L_00381A
	move.l	a7,_exit_sp.l
	jsr	_GameFlow
__exit:
	movea.l	_exit_sp.l,a7
	rts
	.byte	0x4a,0xfc
_ClearBootVars:
	lea	_boot_vars.l,a0
	move.w	#0x2c58,d1
	moveq	#0x0,d0
L_003842:
	move.l	d0,(a0)+
	dbra	d1,L_003842
	rts
_putchx:
	move.l	a2,-(a7)
	bsr.w	putch
	movea.l	(a7)+,a2
	rts
	.byte	0x70,0xff,0x4e,0x75
; boot_main (003858): After the ROM checksum: a developer check (dead: 0x1C8A68 < 0x1D0000),
; logo_intro, clear RAM from _exit_sp (0xFB0 x 16 bytes), then hw_start.
boot_main:
	move.l	#0x1c8a68,d0
	move.l	#0x1d0000,d1
	cmp.l	d0,d1
	bcc.s	L_00387A
	move.l	d0,-(a7)
	move.w	#0xe,d0
	bsr.w	dev_break
	move.l	(a7)+,d0
	tst.w	0x87654321.l
L_00387A:
	jsr	logo_intro
	lea	_exit_sp.l,a0
	move.w	#0xfaf,d1
	moveq	#0x0,d0
L_00388C:
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	dbra	d1,L_00388C
	jmp	hw_start
	.byte	0x60,0xfe
; pad_axes (0038A0): Directions of the pad: Out: d0 = x (-1 left, 1 right, 0), d1 = y (1 up, -1 down,
; 0).
pad_axes:
	moveq	#0x0,d1
	moveq	#0x3,d0
	and.b	_pad_new.w,d0
	beq.s	L_0038B8
	cmpi.w	#0x2,d0
	bhi.s	L_0038B8
	bcs.s	L_0038B6
	moveq	#-1,d1
	bra.s	L_0038B8
L_0038B6:
	moveq	#0x1,d1
L_0038B8:
	moveq	#0xc,d0
	and.b	_pad_new.w,d0
	beq.s	L_0038D2
	cmpi.w	#0x8,d0
	beq.s	L_0038D0
	bcs.s	L_0038CC
	moveq	#0x0,d0
	bra.s	L_0038D2
L_0038CC:
	moveq	#-1,d0
	bra.s	L_0038D2
L_0038D0:
	moveq	#0x1,d0
L_0038D2:
	rts
; dev_break (0038D4): Empty developer hook (d0 = code).
dev_break:
	rts
; hw_start (0038D6): Interrupts off, stacks, Z80 reset, vdp_init, pad_init, clear _snd_state, then the
; main entry main_entry.
hw_start:
	move.w	#0x2700,sr
	lea	_exit_sp.l,a7
	lea	_usp_top.l,a0
	move	a0,usp
	clr.l	_hint_handler.w
	clr.l	_vint_handler.w
	move.b	#0x1,0xa11200.l
	bsr.w	_WaitDmaClear
	bsr.w	vdp_init
	bsr.w	pad_init
	move.w	#0x100,0xa11100.l
	move.w	#0x100,0xa11200.l
	move.w	#0x0,0xa11100.l
	lea	_snd_state.l,a0
	moveq	#0x0,d0
	moveq	#0x2f,d1
L_003926:
	move.l	d0,(a0)+
	dbra	d1,L_003926
	clr.b	_snd_busy.w
	st.b	_cur_track.w
	move.w	#0x9,0xcd86.w
	move.w	#0x300,sr
	bra.w	main_entry
; hblank_vector (003942): HBlank vector: jump to _hint_handler if set, else rte.
hblank_vector:
	move.l	_hint_handler.w,-(a7)
	beq.s	no_handler
	rts
; vblank_vector (00394A): VBlank vector: jump to _vint_handler if set, else rte.
vblank_vector:
	move.l	_vint_handler.w,-(a7)
	beq.s	no_handler
	rts
; no_handler (003952): Drop the pushed (zero) handler and return from the interrupt.
no_handler:
	addq.w	#0x4,a7
; exception_rte (003954): Default exception vector.
exception_rte:
	rte
; vdp_init (003956): Install the HBlank/VBlank handlers, write the VDP registers from vdp_init_regs,
; detect PAL/NTSC (_is_pal, _refresh_hz, HBlank line), clear CRAM, VRAM and VSRAM, 64x64 planes and the
; default plane/window registers, reset the sprite list and clocks.
vdp_init:
	move.l	#0x4202,_hint_handler.w
	move.l	#0x41b0,_vint_handler.w
	move.w	0x41a6.l,_dma_cmd.w
	move.l	0x41a8.l,_dma_cmd+2.w
	move.l	0x41ac.l,_dma_cmd+6.w
	bsr.w	_WaitDmaClear
	lea	0xc00004.l,a0
	move.w	#0x8004,(a0)
	move.w	#0x8144,(a0)
	bsr.w	_WaitFrame
	bsr.w	_WaitFrame
	lea	0xc00004.l,a0
	lea	vdp_init_regs(pc),a1
	move.w	(a1)+,d0
L_0039A4:
	move.w	d0,(a0)
	move.w	(a1)+,d0
	bne.s	L_0039A4
	moveq	#0x3c,d1
	move.w	#0x8a31,d2
	moveq	#0x1,d0
	and.w	(a0),d0
	beq.s	L_0039BE
	moveq	#-1,d0
	moveq	#0x32,d1
	move.w	#0x8a2a,d2
L_0039BE:
	move.b	d0,_is_pal.w
	move.w	d1,_refresh_hz.w
	move.w	d2,(a0)
	addq.b	#0x1,d0
	move.b	d0,_ntsc_step.w
	move.b	#0x5,_ntsc_cycle.w
	bsr.w	_WaitFrame
	bsr.w	clear_cram_tiles
	lea	0xc00004.l,a0
	move.w	#0x8174,(a0)
	move.w	#0x8f01,(a0)
	move.w	#0x93ff,(a0)
	move.w	#0x94ff,(a0)
	move.w	#0x9500,(a0)
	move.w	#0x9600,(a0)
	move.w	#0x9780,(a0)
	move.l	#0x40000080,(a0)
	move.w	#0x0,-0x4(a0)
	bsr.w	_WaitDmaClear
	move.w	#0x8f02,(a0)
	move.l	#0x40000010,(a0)
	moveq	#0x0,d0
	moveq	#0x13,d1
	subq.w	#0x4,a0
L_003A1E:
	move.l	d0,(a0)
	dbra	d1,L_003A1E
	lea	0xc00004.l,a0
	bsr.w	_WaitFrame
	moveq	#0x0,d0
	bsr.w	set_plane_size
	clr.l	_hscroll_a.w
	clr.l	_vscroll_a.w
	move.w	#0x8230,_vdp_planes.w
	move.w	#0x8407,_vdp_planes+2.w
	move.w	#0x8338,_vdp_window.w
	move.w	#0x0,_plane_a_attr.w
	move.w	#0x2000,_plane_b_attr.w
	bsr.w	_RefreshVdp
	clr.w	_anim_ticks.w
	bsr.w	begin_sprites
	moveq	#-1,d0
	move.l	#0x40200000,d1
	moveq	#0x10,d2
	bsr.w	vdp_fill
	clr.b	_vbl_refresh.w
	clr.b	_hint_count.w
	clr.b	_frame_ticks.w
	clr.l	_clock.w
	rts
_WaitFrame:
	lea	0xc00004.l,a0
	moveq	#0x8,d0
L_003A8E:
	and.w	(a0),d0
	bne.s	L_003A8E
L_003A92:
	moveq	#0x8,d0
	and.w	(a0),d0
	beq.s	L_003A92
	rts
; vdp_pal_wait_vcount (003A9A): If the VDP reports PAL, wait_vcount.
vdp_pal_wait_vcount:
	lea	0xc00004.l,a0
	moveq	#0x1,d0
	and.w	(a0),d0
	bne.s	wait_vcount
	rts
; wait_vcount (003AA8): Wait until the V counter is below 0x100 (out of the extra PAL lines).
wait_vcount:
	cmpi.w	#0x100,0xc00008.l
	bcc.s	wait_vcount
	rts
; fade_to_black (003AB4): Darken the palette in 7 steps of 3 frames (palette_dim_step), writing CRAM
; directly.
fade_to_black:
	moveq	#0x6,d7
L_003AB6:
	moveq	#0x2,d6
L_003AB8:
	bsr.s	wait_vcount
	bsr.s	_WaitFrame
	dbra	d6,L_003AB8
	bsr.s	wait_vcount
	bsr.s	palette_dim_step
	dbra	d7,L_003AB6
	rts
; palette_dim_step (003ACA): Wait a frame, darken every _palette colour by one step and write the
; palette to CRAM.
palette_dim_step:
	bsr.s	_WaitFrame
	lea	_palette.w,a0
	moveq	#0x3f,d2
L_003AD2:
	moveq	#0xe,d0
	and.b	(a0),d0
	subq.b	#0x2,d0
	bcc.s	L_003ADC
	clr.b	d0
L_003ADC:
	move.b	d0,(a0)+
	move.b	#0xe0,d0
	and.b	(a0),d0
	subi.b	#0x20,d0
	bcc.s	L_003AEC
	clr.b	d0
L_003AEC:
	moveq	#0xe,d1
	and.b	(a0),d1
	subq.b	#0x2,d1
	bcc.s	L_003AF6
	clr.b	d1
L_003AF6:
	or.b	d1,d0
	move.b	d0,(a0)+
	dbra	d2,L_003AD2
	bsr.s	vdp_pal_wait_vcount
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0xc0000000,(a0)
	subq.w	#0x4,a0
	lea	_palette.w,a1
	moveq	#0x3,d0
L_003B18:
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	dbra	d0,L_003B18
	rts
_ShadowOn:
	move.w	#0x8c89,0xc00004.l
	rts
_ShadowOff:
	move.w	#0x8c81,0xc00004.l
	rts
; set_plane_size (003B42): d0 = 0: 64x64 cells (_plane_pitch 0x80); else 128x32 (_plane_pitch 0x100).
set_plane_size:
	move.w	d0,_plane_size.w
	beq.s	L_003B58
	move.w	#0x9003,0xc00004.l
	move.w	#0x100,_plane_pitch.w
	rts
L_003B58:
	move.w	#0x9011,0xc00004.l
	move.w	#0x80,_plane_pitch.w
	rts
_RefreshVdp:
	lea	0xc00004.l,a0
	move.l	_vdp_planes.w,(a0)
	move.w	_vdp_window.w,(a0)
	move.w	#0x8f02,(a0)
	move.l	#0x7c000002,(a0)
	move.l	_hscroll_a.w,-0x4(a0)
	move.l	#0x40000010,(a0)
	move.l	_vscroll_a.w,-0x4(a0)
	rts
; clear_plane_buf (): Clear plane buffer d0 (0 = _tile_buf, else _tile_buf2), 0x800 bytes.
clear_plane_buf:
	moveq	#0x7,d1
	lea	_tile_buf.l,a0
	ext.l	d0
	beq.w	fill_longs
	lea	_tile_buf2.l,a0
	moveq	#0x0,d0
	bra.w	fill_longs
; fill_plane_buf (003BAE): Fill plane buffer d0 (0 = _tile_buf, else _tile_buf2) with tile word d1.
fill_plane_buf:
	move.w	d0,d2
	move.w	d1,d0
	swap	d0
	move.w	d1,d0
	moveq	#0x7,d1
	lea	_tile_buf.l,a0
	tst.w	d2
	beq.w	fill_longs
	lea	_tile_buf2.l,a0
	bra.w	fill_longs
; window_fill_1 (003BCE): Fill 0xC0 words of the window plane from cell offset 0xC80 with 0x8001.
window_fill_1:
	move.w	#0xc80,d0
	move.w	#0xc0,d2
	moveq	#0x0,d1
	move.b	_vdp_window+1.w,d1
	ror.w	#0x6,d1
	add.w	d0,d1
	lsl.l	#0x2,d1
	lsr.w	#0x2,d1
	swap	d1
	ori.l	#0x40000000,d1
	move.w	#0x8001,d0
	bra.w	vdp_fill
; window_fill_0 (003BF4): Fill 0xC0 words of the window plane from cell offset 0xC80 with 0x8000.
window_fill_0:
	move.w	#0xc80,d0
	move.w	#0xc0,d2
	moveq	#0x0,d1
	move.b	_vdp_window+1.w,d1
	ror.w	#0x6,d1
	add.w	d0,d1
	lsl.l	#0x2,d1
	lsr.w	#0x2,d1
	swap	d1
	ori.l	#0x40000000,d1
	move.w	#0x8000,d0
	bra.w	vdp_fill
; upload_plane (): Copy plane buffer d0 (0 = _tile_buf to plane A, else _tile_buf2 to plane B) to VRAM,
; 25 rows of 40 cells.
upload_plane:
	moveq	#0x18,d6
; upload_plane_rows (003C1C): upload_plane with d6 + 1 rows.
upload_plane_rows:
	moveq	#0x28,d2
	move.w	#0x4000,d1
	tst.w	d0
	bne.s	L_003C32
	lea	_tile_buf.l,a1
	or.w	_plane_a_attr.w,d1
	bra.s	L_003C3C
L_003C32:
	lea	_tile_buf2.l,a1
	or.w	_plane_b_attr.w,d1
L_003C3C:
	move.w	_plane_pitch.w,d5
; dma_plane_rows (003C40): DMA d6 + 1 rows of 40 cells from a1 (80 bytes apart) to VRAM write command
; d1, rows d5 apart.
dma_plane_rows:
	lea	_dma_cmd+0xc.w,a2
	movep.w	d2,-0x5(a2)
	move.l	a1,d2
	lsr.l	#0x1,d2
	bclr	#0x17,d2
	movep.l	d2,-0xd(a2)
	move.w	#0x83,(a2)
	moveq	#0x28,d3
	moveq	#0x50,d4
	lea	0xc00004.l,a0
	move.w	#0x100,0xa11100.l
	move.w	#0x8f02,(a0)
L_003C6E:
	lea	_dma_cmd.w,a2
	movep.w	d2,0x3(a2)
	move.w	#0x8174,(a0)
	move.w	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.w	d1,(a2)
	move.w	(a2)+,(a0)
	move.w	(a2),(a0)
	add.w	d3,d2
	moveq	#0x2,d0
L_003C8A:
	and.w	(a0),d0
	bne.s	L_003C8A
	move.w	d1,(a0)
	move.w	#0x3,(a0)
	move.w	(a1),-0x4(a0)
	adda.w	d4,a1
	add.w	d5,d1
	dbra	d6,L_003C6E
	move.w	#0x0,0xa11100.l
	rts
; plane_add_by_palette (003CAA): Add d2 to every cell of plane buffer d0 whose palette bits equal d1.
plane_add_by_palette:
	tst.w	d0
	bne.s	L_003CB6
	lea	_tile_buf.l,a0
	bra.s	L_003CBC
L_003CB6:
	lea	_tile_buf2.l,a0
L_003CBC:
	move.w	#0x3e7,d3
L_003CC0:
	move.w	(a0)+,d0
	andi.w	#0x6000,d0
	cmp.w	d1,d0
	bne.s	L_003CCE
	add.w	d2,-0x2(a0)
L_003CCE:
	dbra	d3,L_003CC0
	rts
; plane_add_from_tile (003CD4): Add d2 to every cell of plane buffer d0 whose tile number is >= d1.
plane_add_from_tile:
	tst.w	d0
	bne.s	L_003CE0
	lea	_tile_buf.l,a0
	bra.s	L_003CE6
L_003CE0:
	lea	_tile_buf2.l,a0
L_003CE6:
	move.w	#0x3e7,d3
; plane_add_from_tile_at (003CEA): plane_add_from_tile for d3 + 1 cells from a0.
plane_add_from_tile_at:
	move.w	(a0)+,d0
	andi.w	#0x7ff,d0
	cmp.w	d1,d0
	bcs.s	L_003CF8
	add.w	d2,-0x2(a0)
L_003CF8:
	dbra	d3,plane_add_from_tile_at
	rts
; buf_cell_offset (003CFE): Pixel x d0, y d1 -> byte offset of the cell in a 40-cell plane buffer (d1).
buf_cell_offset:
	lsr.w	#0x3,d0
	andi.w	#0xfff8,d1
	add.w	d1,d0
	add.w	d1,d1
	add.w	d1,d1
	add.w	d0,d1
	add.w	d1,d1
	rts
; plane_cell_offset (003D10): Pixel x d0, y d1 -> byte offset of the cell in a VRAM plane of
; _plane_pitch (d1).
plane_cell_offset:
	andi.w	#0xfff8,d1
	moveq	#0x4,d2
	add.b	_plane_pitch.w,d2
	lsl.w	d2,d1
	lsr.w	#0x3,d0
	add.w	d0,d0
	add.w	d0,d1
	rts
; apply_palettes (): Wait for DMA and VBlank, copy the 4 palette lines from _pal_src into _palette,
; upload_palette, then the per-frame VDP work and sound update.
apply_palettes:
	bsr.w	_WaitDmaClear
	bsr.w	_WaitVBlank
	lea	_palette.w,a0
	lea	_pal_src.w,a2
	moveq	#0x3,d1
L_003D36:
	movea.l	(a2)+,a1
	moveq	#0x7,d0
L_003D3A:
	move.l	(a1)+,(a0)+
	dbra	d0,L_003D3A
	dbra	d1,L_003D36
	bsr.s	upload_palette
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_003D6E
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_003D6A
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_003D6A:
	movem.l	(a7)+,d0-d7/a0-a6
L_003D6E:
	rts
; upload_palette (): DMA _palette (64 colours) to CRAM.
upload_palette:
	bsr.w	pal_wait_vcount
	lea	0xc00004.l,a0
	move.l	#0x80c000,d1
	moveq	#0x40,d2
	move.l	#0x7fe5e3,d0
	lea	_dma_cmd.w,a2
	movep.l	d0,-0x1(a2)
	movep.w	d2,0x7(a2)
	move.w	#0x100,0xa11100.l
	move.l	#0x81748f02,(a0)
	move.w	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	d1,(a2)+
	move.w	-(a2),(a0)
	move.w	-(a2),(a0)
	moveq	#0x2,d0
L_003DB0:
	and.w	(a0),d0
	bne.s	L_003DB0
	move.w	d0,0xa11100.l
	rts
; apply_palette_line (003DBC): Copy palette line d0 from _pal_src[d0] into _palette and upload it.
apply_palette_line:
	lea	_pal_src.w,a1
	add.w	d0,d0
	add.w	d0,d0
	movea.l	0(a1,d0.w),a1
	lsl.w	#0x3,d0
	lea	_palette.w,a0
	adda.w	d0,a0
	movem.l	(a1),d0-d7
	movem.l	d0-d7,(a0)
	bset.b	#0x7,_vbl_refresh.w
	moveq	#0x8,d0
	and.w	0xc00004.l,d0
	bne.s	L_003DEC
	bsr.w	_WaitVBlankAll
L_003DEC:
	bsr.s	upload_palette
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_003E16
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_003E12
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_003E12:
	movem.l	(a7)+,d0-d7/a0-a6
L_003E16:
	rts
; set_palette_line (003E18): _pal_src[d0] = a0 and copy its 16 colours into _palette.
set_palette_line:
	lea	_pal_src.w,a1
	add.w	d0,d0
	add.w	d0,d0
	move.l	a0,0(a1,d0.w)
	lsl.w	#0x3,d0
	lea	_palette.w,a1
	adda.w	d0,a1
	movem.l	(a0),d0-d7
	movem.l	d0-d7,(a1)
	rts
; read_cram (003E36): Read CRAM into _palette.
read_cram:
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0x20,(a0)
	subq.w	#0x4,a0
	lea	_palette.w,a1
	moveq	#0x3,d0
L_003E4E:
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	move.l	(a0),(a1)+
	dbra	d0,L_003E4E
	rts
; blank_display (003E64): Empty sprite list, shadow/highlight off, clear CRAM and _palette, tile 0 =
; blank, tile 1 = solid.
blank_display:
	bsr.w	_WaitDmaClear
	bsr.w	begin_sprites
	bsr.w	_LinkSprites
	bsr.w	_WaitVBlank
	bsr.w	end_sprites
	bsr.w	_ShadowOff
	clr.b	_vbl_refresh.w
	bsr.s	clear_cram_tiles
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_003EAA
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_003EA6
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_003EA6:
	movem.l	(a7)+,d0-d7/a0-a6
L_003EAA:
	rts
; clear_cram_tiles (003EAC): Clear CRAM and _palette; VRAM tile 0 = colour 0, tile 1 = colour 15.
clear_cram_tiles:
	bsr.w	pal_wait_vcount
	lea	0xc00004.l,a0
	moveq	#0x0,d0
	move.l	d0,(a0)
	move.w	#0x8f02,(a0)
	move.l	#0xc0000000,(a0)
	moveq	#0x1f,d1
	subq.w	#0x4,a0
	lea	_palette.w,a1
L_003ECC:
	move.l	d0,(a0)
	move.l	d0,(a1)+
	dbra	d1,L_003ECC
	moveq	#0x0,d0
	move.l	#0x40000000,d1
	moveq	#0x10,d2
	bsr.w	vdp_fill
	moveq	#-1,d0
	move.l	#0x40200000,d1
	moveq	#0x10,d2
	bra.w	vdp_fill
; fade_in (): Fade _palette towards the _pal_src lines in 7 steps.
fade_in:
	bsr.w	_WaitVBlankAll
	moveq	#0x6,d7
L_003EF6:
	move.b	#0xfa,_frame_ticks.w
	bsr.s	fade_in_step
L_003EFE:
	move.b	_frame_ticks.w,d0
	bmi.s	L_003EFE
	dbra	d7,L_003EF6
	rts
; fade_in_step (003F0A): Move every _palette colour one step towards its _pal_src colour and upload it.
fade_in_step:
	bsr.w	_WaitVBlank
	moveq	#0x3,d5
	lea	_pal_src.w,a2
	lea	_palette.w,a0
L_003F18:
	movea.l	(a2)+,a1
	moveq	#0xf,d4
L_003F1C:
	moveq	#0xe,d0
	and.b	(a0),d0
	moveq	#0xe,d1
	and.b	(a1)+,d1
	cmp.b	d0,d1
	beq.s	L_003F2A
	addq.b	#0x2,d0
L_003F2A:
	move.b	d0,(a0)+
	move.b	#0xe0,d0
	and.b	(a0),d0
	move.b	#0xe0,d1
	and.b	(a1),d1
	cmp.b	d0,d1
	beq.s	L_003F40
	addi.b	#0x20,d0
L_003F40:
	moveq	#0xe,d2
	and.b	(a0),d2
	moveq	#0xe,d1
	and.b	(a1)+,d1
	cmp.b	d2,d1
	beq.s	L_003F4E
	addq.b	#0x2,d2
L_003F4E:
	or.b	d2,d0
	move.b	d0,(a0)+
	dbra	d4,L_003F1C
	dbra	d5,L_003F18
	bsr.w	upload_palette
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_003F86
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_003F82
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_003F82:
	movem.l	(a7)+,d0-d7/a0-a6
L_003F86:
	rts
; fade_out (): Fade _palette to black in 7 steps, then blank_display.
fade_out:
	moveq	#0x6,d7
L_003F8A:
	move.b	#0xfa,_frame_ticks.w
	bsr.s	fade_out_step
L_003F92:
	move.b	_frame_ticks.w,d0
	bmi.s	L_003F92
	dbra	d7,L_003F8A
	bra.w	blank_display
; fade_out_step (003FA0): Darken every _palette colour by one step and upload it.
fade_out_step:
	bsr.w	_WaitVBlank
	lea	_palette.w,a0
	moveq	#0x3f,d2
L_003FAA:
	moveq	#0xe,d0
	and.b	(a0),d0
	subq.b	#0x2,d0
	bcc.s	L_003FB4
	clr.b	d0
L_003FB4:
	move.b	d0,(a0)+
	move.b	#0xe0,d0
	and.b	(a0),d0
	subi.b	#0x20,d0
	bcc.s	L_003FC4
	clr.b	d0
L_003FC4:
	moveq	#0xe,d1
	and.b	(a0),d1
	subq.b	#0x2,d1
	bcc.s	L_003FCE
	clr.b	d1
L_003FCE:
	or.b	d1,d0
	move.b	d0,(a0)+
	dbra	d2,L_003FAA
	bsr.w	upload_palette
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_004002
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_003FFE
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_003FFE:
	movem.l	(a7)+,d0-d7/a0-a6
L_004002:
	rts
; half_bright (004004): Write _palette to CRAM at half brightness.
half_bright:
	bsr.w	_WaitVBlank
	bsr.w	pal_wait_vcount
	moveq	#0x3f,d7
	lea	_palette.w,a1
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0xc0000000,(a0)
	subq.w	#0x4,a0
	move.w	#0x666,d1
L_004028:
	move.w	(a1)+,d0
	lsr.w	#0x1,d0
	and.w	d1,d0
	move.w	d0,(a0)
	dbra	d7,L_004028
	bsr.w	upload_palette
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_004060
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_00405C
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_00405C:
	movem.l	(a7)+,d0-d7/a0-a6
L_004060:
	rts
; vram_alloc_reset (004062): Next free VRAM tile = 2.
vram_alloc_reset:
	move.w	#0x2,_vram_next.w
	rts
; vram_alloc (00406A): Reserve d0 tiles. Out: d0 = first tile.
vram_alloc:
	move.w	_vram_next.w,-(a7)
	add.w	d0,_vram_next.w
	move.w	(a7)+,d0
	rts
; dma_to_tile (004076): DMA d2 words from a1 to VRAM tile d1.
dma_to_tile:
	ext.l	d1
	lsl.l	#0x7,d1
	lsr.w	#0x2,d1
	ori.l	#0x804000,d1
	lea	0xc00004.l,a0
; dma_vram (004088): DMA d2 words from a1 using VRAM/CRAM command d1 (a0 = VDP control); the first word
; is rewritten by hand after the DMA.
dma_vram:
	move.l	a1,d0
	lsr.l	#0x1,d0
	bclr	#0x17,d0
	lea	_dma_cmd.w,a2
	movep.l	d0,-0x1(a2)
	movep.w	d2,0x7(a2)
	move.w	#0x100,0xa11100.l
	move.l	#0x81748f02,(a0)
	move.w	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	d1,(a2)+
	move.w	-(a2),(a0)
	move.w	-(a2),(a0)
	moveq	#0x2,d0
L_0040B8:
	and.w	(a0),d0
	bne.s	L_0040B8
	move.w	d0,0xa11100.l
	moveq	#0x7f,d0
	and.w	(a2),d0
	move.w	d1,(a0)
	move.w	d0,(a0)
	move.w	(a1),-0x4(a0)
	rts
_ResetDmaQueue:
	move.w	#0xcc70,_vdp_queue_end.w
	rts
; dma_queue_add (0040D8): Queue a DMA (a1 source, d1 command, d2 words) for flush_dma; ignored when the
; queue is full.
dma_queue_add:
	movea.w	_vdp_queue_end.w,a0
	cmpa.w	#0xcd38,a0
	bcc.s	L_0040EC
	move.l	a1,(a0)+
	move.l	d1,(a0)+
	move.w	d2,(a0)+
	move.w	a0,_vdp_queue_end.w
L_0040EC:
	rts
; flush_dma (): Run every DMA queued by dma_queue_add (does not reset the queue).
flush_dma:
	lea	_vdp_queue_end.w,a3
	move.w	(a3)+,d3
	sub.w	a3,d3
	lsr.b	#0x1,d3
	beq.s	L_00410C
	lea	0xc00004.l,a0
L_004100:
	movea.l	(a3)+,a1
	move.l	(a3)+,d1
	move.w	(a3)+,d2
	bsr.s	dma_vram
	subq.w	#0x5,d3
	bne.s	L_004100
L_00410C:
	rts
; vdp_fill (00410E): Write word d0 d2 times at VDP command d1.
vdp_fill:
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	d1,(a0)
	subq.w	#0x4,a0
	bra.s	L_004120
L_00411E:
	move.w	d0,(a0)
L_004120:
	dbra	d2,L_00411E
	rts
_WaitDmaClear:
	moveq	#0x2,d0
L_004128:
	and.w	0xc00004.l,d0
	bne.s	L_004128
	move.w	d0,0xa11100.l
	rts
_WaitVBlankAll:
	st.b	_vbl_wait.w
L_00413C:
	tst.b	_vbl_wait.w
	bne.s	L_00413C
	rts
_WaitVBlank:
	move.w	#0xff80,_vbl_wait.w
L_00414A:
	tst.b	_vbl_wait.w
	bne.s	L_00414A
	rts
_FrameEnd:
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_004176
	movem.l	d0-d7/a0-a6,-(a7)
	tst.b	_ntsc_cycle.w
	beq.s	L_004172
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_004172:
	movem.l	(a7)+,d0-d7/a0-a6
L_004176:
	rts
; pal_wait_vcount (004178): If _is_pal, wait until the V counter is below 0x100.
pal_wait_vcount:
	tst.b	_is_pal.w
	beq.s	L_004188
L_00417E:
	cmpi.w	#0x100,0xc00008.l
	bcc.s	L_00417E
L_004188:
	rts
; vdp_init_regs (00418A): VDP register writes for vdp_init (0-terminated).
vdp_init_regs:
	.byte	0x80,0x14,0x81,0x64,0x85,0x5c,0x86,0x00,0x87,0x00,0x88,0x00,0x89,0x00,0x8b,0x00
	.byte	0x8c,0x81,0x8d,0x2f,0x8e,0x00,0x91,0x00,0x92,0x99,0x00,0x00,0x97,0x00,0x96,0x00
	.byte	0x95,0x00,0x94,0x00,0x93,0x00
; vblank_handler (0041B0): VBlank: read_pads, release _vbl_wait, count frames, step the NTSC/PAL cycle,
; run the VDP work (scroll.s vblank_vdp_work) and the sound update unless deferred, then fall into
; hblank_handler.
vblank_handler:
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	read_pads
	clr.b	_vbl_wait.w
	addq.w	#0x1,_vbl_count.w
	addq.w	#0x1,_anim_ticks.w
	move.b	_ntsc_step.w,d0
	sub.b	d0,_ntsc_cycle.w
	bpl.s	L_0041D4
	move.b	#0x5,_ntsc_cycle.w
L_0041D4:
	move.b	_vbl_refresh.w,d0
	bgt.s	L_004218
	beq.s	L_0041E4
	bclr.b	#0x7,_vbl_refresh.w
	bra.s	L_0041FE
L_0041E4:
	tst.b	_snd_busy.w
	bne.s	L_0041FE
	tst.b	_ntsc_cycle.w
	beq.s	L_0041FE
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_0041FE:
	movem.l	(a7)+,d0-d7/a0-a6
; hblank_handler (004202): HBlank: count _frame_ticks and _clock on 3 of every 4 calls.
hblank_handler:
	subq.b	#0x1,_hint_count.w
	bcs.s	L_004212
	addq.b	#0x1,_frame_ticks.w
	addq.l	#0x1,_clock.w
	rte
L_004212:
	addq.b	#0x3,_hint_count.w
	rte
L_004218:
	bsr.w	vblank_vdp_work
	bra.s	L_0041E4
; pad_init (00421E): Set up the pad ports and clear the pad state.
pad_init:
	lea	0xa10000.l,a0
	move.w	#0x100,d0
	move.w	d0,0xa11100.l
L_00422E:
	and.w	0xa11100.l,d0
	bne.s	L_00422E
	moveq	#0x0,d0
	move.b	d0,0x3(a0)
	move.b	d0,0x5(a0)
	move.b	d0,0x7(a0)
	move.b	#0x40,0x9(a0)
	move.b	#0x40,0xb(a0)
	move.b	d0,0xd(a0)
	move.b	d0,0x13(a0)
	move.b	d0,0x19(a0)
	move.b	d0,0x1f(a0)
	move.w	#0x0,0xa11100.l
	lea	_pad_new.w,a0
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	clr.l	(a0)+
	rts
_LatchPadState:
	lea	_abort_flag.w,a0
	move.b	(a0)+,0x7(a0)
	moveq	#0x6,d1
L_004288:
	move.b	(a0)+,d0
	beq.s	L_004292
	tst.b	0x7(a0)
	bne.s	L_004296
L_004292:
	move.b	d0,0x7(a0)
L_004296:
	dbra	d1,L_004288
	rts
; read_pads (00429C): Read both 3-button pads: Start, A, B, C, directions (_pad_new) and their 8-way
; direction (_pad_dir), same for pad 2.
read_pads:
	lea	0xa10003.l,a0
	move.w	0xa11100.l,d1
	move.w	#0x100,d0
	move.w	d0,0xa11100.l
L_0042B2:
	and.w	0xa11100.l,d0
	bne.s	L_0042B2
	move.b	#0x0,(a0)
	move.b	#0x0,0x2(a0)
	move.b	(a0),d0
	bclr	#0x5,d0
	bne.s	L_0042D2
	tst.b	_abort_flag.w
	bne.s	L_0042D6
L_0042D2:
	seq.b	_abort_flag.w
L_0042D6:
	bclr	#0x4,d0
	seq.b	_btn_a.w
	move.b	0x2(a0),d0
	bclr	#0x5,d0
	bne.s	L_0042EE
	tst.b	_pad2_start.w
	bne.s	L_0042F2
L_0042EE:
	seq.b	_pad2_start.w
L_0042F2:
	bclr	#0x4,d0
	seq.b	_pad2_btn_a.w
	move.b	#0x40,(a0)
	move.b	#0x40,0x2(a0)
	move.b	(a0),d0
	bclr	#0x4,d0
	seq.b	_btn_b.w
	bclr	#0x5,d0
	seq.b	_btn_c.w
	not.b	d0
	andi.w	#0xf,d0
	move.b	d0,_pad_new.w
	add.w	d0,d0
	move.w	pad_dir_table(pc,d0.w),_pad_dir.w
	move.b	0x2(a0),d0
	not.w	d1
	andi.w	#0x100,d1
	move.w	d1,0xa11100.l
	bclr	#0x4,d0
	seq.b	_pad2_btn_b.w
	bclr	#0x5,d0
	seq.b	_pad2_btn_c.w
	not.b	d0
	andi.w	#0xf,d0
	move.b	d0,_pad2_new.w
	add.w	d0,d0
	move.w	pad_dir_table(pc,d0.w),_pad2_dir.w
	rts
; pad_dir_table (00435C): Direction bits -> 8-way direction (0-7, -1 = none).
pad_dir_table:
	.byte	0xff,0xff,0x00,0x00,0x00,0x04,0xff,0xff,0x00,0x06,0x00,0x07,0x00,0x05,0x00,0x06
	.byte	0x00,0x02,0x00,0x01,0x00,0x03,0x00,0x02,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff
; wait_or_start (00437C): Wait d0 + 1 periods of 20 ticks; Start ends the wait (sets _abort_flag 0x7F).
wait_or_start:
	move.b	#0xec,_frame_ticks.w
L_004382:
	tst.b	_frame_ticks.w
	bne.s	L_004382
	tst.b	_abort_flag.w
	bpl.s	L_004396
	move.b	#0x7f,_abort_flag.w
	rts
L_004396:
	dbra	d0,wait_or_start
	rts
; wait_ticks (00439C): Wait d0 + 1 periods of 20 ticks.
wait_ticks:
	move.b	#0xec,_frame_ticks.w
L_0043A2:
	tst.b	_frame_ticks.w
	bmi.s	L_0043A2
	dbra	d0,wait_ticks
	rts
begin_sprites:
	lea	_sprite_len.w,a0
	move.w	#0x8,(a0)+
	move.l	#0x1480301,(a0)+
	moveq	#0x1,d0
	move.l	d0,(a0)+
	move.l	#0x1480300,(a0)+
	moveq	#0x0,d0
	move.l	d0,(a0)+
	moveq	#0x6,d4
	moveq	#0x20,d3
	moveq	#0x1,d0
	move.w	#0x80,d1
	moveq	#0x0,d2
L_0043D6:
	lea	0x6a8.w,a0
	bsr.w	queue_sprite_hw
	add.w	d3,d1
	dbra	d4,L_0043D6
	rts
; _ResetSprites (0043E6): Reset the sprite list to its 2 fixed entries.
_ResetSprites:
	lea	_sprite_len.w,a0
	move.w	#0x8,(a0)+
	move.l	#0x1480301,(a0)+
	moveq	#0x1,d0
	move.l	d0,(a0)+
	move.l	#0x1480300,(a0)+
	moveq	#0x0,d0
	move.l	d0,(a0)+
	rts
; _LinkSprites (004404): Set the link field of every sprite in the list.
_LinkSprites:
	lea	_sprite_len.w,a0
	move.w	(a0)+,d0
	lea	0x3(a0,d0.w),a0
	lsr.w	#0x3,d0
	move.b	d0,_sprite_list+8+3.w
	subq.b	#0x1,d0
	beq.s	L_004420
L_004418:
	move.b	d0,(a0)
	subq.w	#0x8,a0
	subq.w	#0x1,d0
	bne.s	L_004418
L_004420:
	rts
; end_sprites (): DMA the sprite list to the sprite table (VRAM 0x7800).
end_sprites:
	lea	_sprite_len.w,a1
; dma_sprite_list (004426): DMA the sprite list at a1 to the sprite table.
dma_sprite_list:
	move.w	(a1)+,d2
	addq.w	#0x8,d2
	lsr.w	#0x1,d2
	move.l	#0x827800,d1
	lea	0xc00004.l,a0
	bra.w	dma_vram
; queue_sprite (): Add sprite piece a0 (size, tile) at screen x d0, y d1 with tile offset d2.
queue_sprite:
	addi.w	#0x80,d0
	addi.w	#0x80,d1
; queue_sprite_hw (): queue_sprite with VDP coordinates (x, y already + 0x80).
queue_sprite_hw:
	lea	_sprite_len.w,a1
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_bottom (004458): queue_sprite anchored at the bottom of the piece.
queue_sprite_bottom:
	moveq	#0x3,d3
	and.b	(a0),d3
	lsl.w	#0x3,d3
	sub.w	d3,d1
	addi.w	#0x80,d0
	addi.w	#0x78,d1
	lea	_sprite_len.w,a1
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_yflip_bottom (00447C): queue_sprite_bottom with y mirrored (0x140 - y).
queue_sprite_yflip_bottom:
	moveq	#0x3,d3
	and.b	(a0),d3
	lsl.w	#0x3,d3
	add.w	d3,d1
	neg.w	d1
	addi.w	#0x140,d1
	addi.w	#0x80,d0
	lea	_sprite_len.w,a1
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_yflip (0044A2): queue_sprite with y mirrored (0x148 - y).
queue_sprite_yflip:
	neg.w	d1
	addi.w	#0x148,d1
	addi.w	#0x80,d0
	lea	_sprite_len.w,a1
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_lim (0044C0): queue_sprite, dropped when the list holds 75 sprites.
queue_sprite_lim:
	addi.w	#0x80,d0
	addi.w	#0x80,d1
; queue_sprite_hw_lim (0044C8): queue_sprite_hw, dropped when the list holds 75 sprites.
queue_sprite_hw_lim:
	lea	_sprite_len.w,a1
	cmpi.w	#0x258,(a1)
	bcc.s	sprite_list_full
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_bottom_lim (0044E2): queue_sprite_bottom, dropped when the list holds 75 sprites.
queue_sprite_bottom_lim:
	moveq	#0x3,d3
	and.b	(a0),d3
	lsl.w	#0x3,d3
	sub.w	d3,d1
	addi.w	#0x80,d0
	addi.w	#0x78,d1
	lea	_sprite_len.w,a1
	cmpi.w	#0x258,(a1)
	bcc.s	sprite_list_full
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; sprite_list_full (00450C): Skip piece a0.
sprite_list_full:
	addq.w	#0x4,a0
	rts
; queue_sprite_yflip_bottom_lim (004510): queue_sprite_yflip_bottom, dropped when the list holds 75
; sprites.
queue_sprite_yflip_bottom_lim:
	moveq	#0x3,d3
	and.b	(a0),d3
	lsl.w	#0x3,d3
	add.w	d3,d1
	neg.w	d1
	addi.w	#0x140,d1
	addi.w	#0x80,d0
	lea	_sprite_len.w,a1
	cmpi.w	#0x258,(a1)
	bcc.s	sprite_list_full
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; queue_sprite_yflip_lim (00453C): queue_sprite_yflip, dropped when the list holds 75 sprites.
queue_sprite_yflip_lim:
	neg.w	d1
	addi.w	#0x148,d1
	addi.w	#0x80,d0
	lea	_sprite_len.w,a1
	cmpi.w	#0x258,(a1)
	bcc.s	sprite_list_full
	addq.w	#0x8,(a1)
	adda.w	(a1)+,a1
	move.w	d1,(a1)+
	move.w	(a0)+,(a1)+
	add.w	(a0)+,d2
	move.w	d2,(a1)+
	move.w	d0,(a1)+
	rts
; text_reset (004560): Text position 0,0 in _tile_buf.
text_reset:
	lea	_text_col.w,a1
	clr.l	(a1)+
	move.l	#_tile_buf,(a1)+
	clr.l	(a1)+
	clr.w	(a1)+
	rts
; load_font (004572): Load font d0 (descriptor table at ROM 0x6DC; negative = also the second colour
; set): reserve VRAM tiles and DMA the glyphs.
load_font:
	lea	0x6dc.w,a0
	moveq	#0x0,d3
	tst.w	d0
	bpl.s	L_004580
	neg.w	d0
	moveq	#0x2,d3
L_004580:
	lea	-0x1(a0,d0.w),a0
	move.b	0x1(a0),d0
	move.w	d0,d2
	lsl.w	#0x4,d2
	movea.l	a0,a1
	adda.w	0x4(a0),a1
	bsr.w	vram_alloc
	move.w	d0,d1
	addi.w	#0x2000,d0
	move.w	d0,-0x3978(a0)
	adda.w	d3,a0
	move.w	d0,-0x3976(a0)
	tst.w	d3
	beq.w	dma_to_tile
	adda.w	d2,a1
	adda.w	d2,a1
	bra.w	dma_to_tile
text_color:
	subq.w	#0x2,d0
	beq.s	L_0045C0
	move.w	-0x3976(a2),-0x3978(a2)
	rts
L_0045C0:
	move.w	-0x3974(a2),-0x3978(a2)
	rts
text_flags:
	add.b	d0,d0
	andi.b	#0x7,-0x3978(a2)
	or.b	d0,-0x3978(a2)
	rts
; text_at_bytes (0045D6): text_at with x, y read from the bytes at a0.
text_at_bytes:
	moveq	#0x0,d0
	move.b	(a0)+,d0
	moveq	#0x0,d1
	move.b	(a0)+,d1
; text_at (): Text position: cell x d0, row d1 of the plane buffers (x >= 128 = _tile_buf2).
text_at:
	movem.w	d0-d1,_text_col.w
	lea	_tile_buf.l,a1
	add.b	d0,d0
	bcc.s	L_0045F2
	adda.w	#0x800,a1
L_0045F2:
	mulu.w	#0x50,d1
	add.w	d1,d0
	adda.w	d0,a1
	move.l	a1,_text_ptr.w
	rts
; text_newline (004600): Next row, back to the line's column.
text_newline:
	movem.w	_text_col.w,d0-d1
	addq.w	#0x1,d1
	bra.s	text_at
; print (): Print the 0-terminated string a0 with font d0 (0x17 = position bytes follow, negative =
; flags).
print:
	.word	0x4cfb,0x0c00,0x0064	; movem.l $4670(pc, d0.w), a2-a3
L_004610:
	move.b	(a0)+,d0
	beq.s	L_00462C
	cmpi.b	#0x17,d0
	beq.s	L_004624
	ext.w	d0
	bmi.w	L_004628
	jsr	(a3)
	bra.s	L_004610
L_004624:
	bsr.s	text_at_bytes
	bra.s	L_004610
L_004628:
	bsr.s	text_flags
	bra.s	L_004610
L_00462C:
	rts
; print_wrap (): Print a0 with font d0 up to d1 characters, breaking at a space. Out: a0 = rest of the
; text.
print_wrap:
	movem.l	font_table(pc,d0.w),a2-a3
	movea.l	a0,a1
	movea.l	a1,a4
	subq.w	#0x1,d1
L_00463A:
	move.b	(a1)+,d0
	beq.s	L_004654
	cmpi.b	#0x20,d0
	bne.s	L_004646
	movea.l	a1,a4
L_004646:
	dbra	d1,L_00463A
	move.b	(a1)+,d0
	beq.s	L_004654
	cmpi.b	#0x20,d0
	bne.s	L_004656
L_004654:
	movea.l	a1,a4
L_004656:
	move.l	a4,d1
	sub.l	a0,d1
	beq.s	L_004668
	subq.w	#0x2,d1
L_00465E:
	move.b	(a0)+,d0
	ext.w	d0
	jsr	(a3)
	dbra	d1,L_00465E
L_004668:
	cmpi.b	#0x20,(a0)+
	beq.s	L_004668
	subq.w	#0x1,a0
	rts
; font_table (004672): Per font: descriptor (ROM), character routine.
font_table:
	.byte	0x00,0x00,0x06,0xdc,0x00,0x00,0x46,0xca,0x00,0x00,0x06,0xe2,0x00,0x00,0x46,0xca
	.byte	0x00,0x00,0x06,0xe8,0x00,0x00,0x47,0x0a,0x00,0x00,0x06,0xee,0x00,0x00,0x47,0x50
	.byte	0x00,0x00,0x06,0xf4,0x00,0x00,0x47,0xa8,0x00,0x00,0x06,0xfa,0x00,0x00,0x47,0xa8
	.byte	0x00,0x00,0x07,0x00,0x00,0x00,0x47,0xa8,0x00,0x00,0x07,0x06,0x00,0x00,0x47,0xa8
; text_skip (0046B2): Move the text pointer forward by the font's cell step.
text_skip:
	move.w	0x2(a2),d0
	add.w	d0,_text_ptr+2.w
	rts
; text_back (0046BC): Move the text pointer back by the font's cell step.
text_back:
	move.w	0x2(a2),d0
	sub.w	d0,_text_ptr+2.w
	rts
; putch (0046C6): Print character d0 with the default font (ROM 0x6E2).
putch:
	lea	0x6e2.w,a2
; put_char_1x1 (0046CA): Character routine: one cell per character.
put_char_1x1:
	sub.b	(a2),d0
	bcc.s	L_0046FA
	add.b	(a2),d0
	cmpi.b	#0x8,d0
	beq.s	text_back
	cmpi.b	#0xd,d0
	beq.w	text_newline
	cmpi.b	#0x2,d0
	bls.w	text_color
	cmpi.b	#0x1f,d0
	bne.s	text_skip
	moveq	#0x0,d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	move.w	a1,_text_ptr+2.w
	rts
L_0046FA:
	add.w	-0x3978(a2),d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	move.w	a1,_text_ptr+2.w
	rts
; put_char_2x1 (00470A): Character routine: two cells side by side.
put_char_2x1:
	sub.b	(a2),d0
	bcc.s	L_00473A
	add.b	(a2),d0
	cmpi.b	#0x8,d0
	beq.s	text_back
	cmpi.b	#0xd,d0
	beq.w	text_newline
	cmpi.b	#0x2,d0
	bls.w	text_color
	cmpi.b	#0x1f,d0
	bne.s	text_skip
	moveq	#0x0,d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	move.w	a1,_text_ptr+2.w
	rts
L_00473A:
	add.w	d0,d0
	add.w	-0x3978(a2),d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	addq.w	#0x1,d0
	move.w	d0,(a1)+
	move.w	a1,_text_ptr+2.w
	rts
; put_char_2x2 (004750): Character routine: 2x2 cells.
put_char_2x2:
	sub.b	(a2),d0
	bcc.s	L_004784
	add.b	(a2),d0
	cmpi.b	#0x8,d0
	beq.w	text_back
	cmpi.b	#0xd,d0
	beq.w	text_newline
	cmpi.b	#0x2,d0
	bls.w	text_color
	cmpi.b	#0x1f,d0
	bne.w	text_skip
	moveq	#0x0,d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	move.w	a1,_text_ptr+2.w
	rts
L_004784:
	add.w	d0,d0
	add.w	d0,d0
	add.w	-0x3978(a2),d0
	movea.l	_text_ptr.w,a1
	move.w	d0,(a1)+
	addq.w	#0x1,d0
	move.w	d0,0x4e(a1)
	addq.w	#0x1,d0
	move.w	d0,(a1)+
	addq.w	#0x1,d0
	move.w	d0,0x4e(a1)
	move.w	a1,_text_ptr+2.w
	rts
; put_char_bitmap (0047A8): Character routine: draw the 8x8 glyph into the bitmap at _text_x, _text_y
; (proportional width).
put_char_bitmap:
	sub.b	(a2),d0
	bcc.s	L_0047C8
	add.b	(a2),d0
	cmpi.b	#0x8,d0
	beq.w	L_0047F0
	cmpi.b	#0xd,d0
	bne.s	L_0047E4
	move.w	_text_left.w,_text_x.w
	addq.w	#0x8,_text_y.w
	rts
L_0047C8:
	movem.l	d1-d6/a0/a2-a4,-(a7)
	lsl.w	#0x5,d0
	movea.l	0x2(a2),a0
	adda.w	d0,a0
	movem.w	_text_x.w,d0-d1
	moveq	#0x8,d6
	bsr.w	overlay_glyph
	movem.l	(a7)+,d1-d6/a0/a2-a4
L_0047E4:
	moveq	#0x0,d0
	move.b	0x1(a2),d0
	add.w	d0,_text_x.w
	rts
L_0047F0:
	moveq	#0x0,d0
	move.b	0x1(a2),d0
	sub.w	d0,_text_x.w
	rts
; text_cursor (): Bitmap text position x d0, y d1 (also the line start).
text_cursor:
	movem.w	d0-d1,_text_x.w
	move.w	d0,_text_left.w
	rts
; fill_rect (): Fill d2 x d3 cells of the plane buffers at cell x d0, row d1 with tile word d4.
fill_rect:
	lea	_tile_buf.l,a1
	add.b	d0,d0
	bcc.s	L_004816
	adda.w	#0x800,a1
L_004816:
	mulu.w	#0x50,d1
	add.w	d1,d0
	adda.w	d0,a1
	subq.w	#0x1,d2
	subq.w	#0x1,d3
L_004822:
	movea.l	a1,a0
	move.w	d2,d1
L_004826:
	move.w	d4,(a0)+
	dbra	d1,L_004826
	adda.w	#0x50,a1
	dbra	d3,L_004822
	rts
; unpack (): LZSS: unpack d0 bytes at a1 to a2 (4 KB window in _grid, 0xFEE start).
unpack:
	movem.l	d4-d5/a4,-(a7)
	lea	_grid.l,a3
	add.l	a1,d0
	movea.l	d0,a4
	lea	(a3),a0
	move.w	#0x3fb,d1
	moveq	#0x0,d0
L_00484C:
	move.l	d0,(a0)+
	dbra	d1,L_00484C
	move.w	#0xfee,d3
	moveq	#0x0,d5
	move.w	#0xfff,d2
L_00485C:
	lsr.w	#0x1,d5
	btst	#0x8,d5
	bne.s	L_004870
	cmpa.l	a4,a1
	bcc.s	L_0048C2
	moveq	#0x0,d4
	move.b	(a1)+,d4
	moveq	#-1,d5
	move.b	d4,d5
L_004870:
	btst	#0x0,d5
	beq.s	L_00488A
	cmpa.l	a4,a1
	bcc.s	L_0048C2
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,(a2)+
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	bra.s	L_00485C
L_00488A:
	cmpa.l	a4,a1
	bcc.s	L_0048C2
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d0
	cmpa.l	a4,a1
	bcc.s	L_0048C2
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d1
	lsl.w	#0x4,d4
	move.b	d0,d4
	move.w	d4,d0
	andi.w	#0xf,d1
	addq.w	#0x2,d1
L_0048AA:
	move.b	0(a3,d0.w),d4
	addq.w	#0x1,d0
	and.w	d2,d0
	move.b	d4,(a2)+
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	dbra	d1,L_0048AA
	bra.s	L_00485C
L_0048C2:
	movem.l	(a7)+,d4-d5/a4
	rts
; unpack_to_vram (0048C8): unpack straight to VRAM address d1. Out: d1 = bytes written.
unpack_to_vram:
	movem.l	d4-d6/a4-a5,-(a7)
	lsl.l	#0x2,d1
	lsr.w	#0x2,d1
	ori.w	#0x4000,d1
	swap	d1
	lea	0xc00004.l,a2
	move.w	#0x8f02,(a2)
	move.l	d1,(a2)
	subq.w	#0x4,a2
	subq.w	#0x2,a7
	movea.l	a7,a5
	moveq	#0x0,d6
	lea	_grid.l,a3
	add.l	a1,d0
	movea.l	d0,a4
	lea	(a3),a0
	move.w	#0x3fb,d1
	moveq	#0x0,d0
L_0048FC:
	move.l	d0,(a0)+
	dbra	d1,L_0048FC
	move.w	#0xfee,d3
	moveq	#0x0,d5
	move.w	#0xfff,d2
L_00490C:
	lsr.w	#0x1,d5
	btst	#0x8,d5
	bne.s	L_004920
	cmpa.l	a4,a1
	bcc.s	L_004972
	moveq	#0x0,d4
	move.b	(a1)+,d4
	moveq	#-1,d5
	move.b	d4,d5
L_004920:
	btst	#0x0,d5
	beq.s	L_00493A
	cmpa.l	a4,a1
	bcc.s	L_004972
	moveq	#0x0,d4
	move.b	(a1)+,d4
	bsr.s	vram_put_byte
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	bra.s	L_00490C
L_00493A:
	cmpa.l	a4,a1
	bcc.s	L_004972
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d0
	cmpa.l	a4,a1
	bcc.s	L_004972
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d1
	lsl.w	#0x4,d4
	move.b	d0,d4
	move.w	d4,d0
	andi.w	#0xf,d1
	addq.w	#0x2,d1
L_00495A:
	move.b	0(a3,d0.w),d4
	addq.w	#0x1,d0
	and.w	d2,d0
	bsr.s	vram_put_byte
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	dbra	d1,L_00495A
	bra.s	L_00490C
L_004972:
	btst	#0x0,d6
	beq.s	L_00497C
	moveq	#0x0,d4
	bsr.s	vram_put_byte
L_00497C:
	move.w	d6,d1
	addq.w	#0x2,a7
	movem.l	(a7)+,d4-d6/a4-a5
	rts
; vram_put_byte (004986): Write unpacked byte d4 to the VDP (pairs into words).
vram_put_byte:
	addq.w	#0x1,d6
	btst	#0x0,d6
	bne.s	L_004994
	move.b	d4,(a5)+
	move.w	-(a5),(a2)
	rts
L_004994:
	move.b	d4,(a5)+
	rts
; clip_line (004998): Clip the line x0 d0, y0 d1, dx d2, dy d3 to the 32x24-cell screen; carry set =
; nothing visible.
clip_line:
	move.w	d3,-(a7)
	move.w	d2,-(a7)
	move.w	d3,d4
	bpl.s	L_0049A2
	neg.w	d4
L_0049A2:
	move.w	d4,-(a7)
	move.w	d2,d4
	bpl.s	L_0049AA
	neg.w	d4
L_0049AA:
	move.w	d4,-(a7)
	add.w	d0,d2
	add.w	d1,d3
	moveq	#0x0,d4
	cmpi.w	#0x20,d0
	bcs.s	L_0049C4
	bge.s	L_0049C0
	bset	#0x7,d4
	bra.s	L_0049C4
L_0049C0:
	bset	#0x6,d4
L_0049C4:
	cmpi.w	#0x18,d1
	bcs.s	L_0049D6
	bge.s	L_0049D2
	bset	#0x1,d4
	bra.s	L_0049D6
L_0049D2:
	bset	#0x0,d4
L_0049D6:
	moveq	#0x0,d5
	cmpi.w	#0x20,d2
	bcs.s	L_0049EA
	bge.s	L_0049E6
	bset	#0x7,d5
	bra.s	L_0049EA
L_0049E6:
	bset	#0x6,d5
L_0049EA:
	cmpi.w	#0x18,d3
	bcs.s	L_0049FC
	bge.s	L_0049F8
	bset	#0x1,d5
	bra.s	L_0049FC
L_0049F8:
	bset	#0x0,d5
L_0049FC:
	move.b	d4,d7
	and.b	d5,d7
	bne.s	L_004A2E
	tst.b	d4
	beq.s	L_004A08
	bsr.s	clip_end
L_004A08:
	move.b	d5,d4
	beq.s	L_004A16
	exg.l	d0,d2
	exg.l	d1,d3
	bsr.s	clip_end
	move.w	d3,d1
	move.w	d2,d0
L_004A16:
	move.w	(a7)+,d2
	bmi.s	L_004A30
	move.w	(a7)+,d3
	bmi.s	L_004A32
	tst.w	(a7)+
	bpl.s	L_004A24
	neg.w	d2
L_004A24:
	tst.w	(a7)+
	bpl.s	L_004A2C
	neg.w	d3
	tst.w	d3
L_004A2C:
	rts
L_004A2E:
	addq.w	#0x2,a7
L_004A30:
	addq.w	#0x2,a7
L_004A32:
	move.w	(a7)+,d2
	move.w	(a7)+,d3
	ori.b	#0x1,ccr
	rts
; clip_end (004A3C): Move one line end to the screen edge given its outcode d4.
clip_end:
	add.b	d4,d4
	bcs.s	L_004A96
	bmi.s	L_004ABC
	subq.b	#0x2,d4
	beq.s	L_004A6A
L_004A46:
	neg.w	d1
	sub.w	d1,0x6(a7)
	muls.w	0x8(a7),d1
	divs.w	0xa(a7),d1
	add.w	d1,d0
	cmpi.w	#0x20,d0
	bcc.s	L_004A90
	tst.w	d1
	bpl.s	L_004A62
	neg.w	d1
L_004A62:
	sub.w	d1,0x4(a7)
	moveq	#0x0,d1
	rts
L_004A6A:
	subi.w	#0x17,d1
	sub.w	d1,0x6(a7)
	muls.w	0x8(a7),d1
	divs.w	0xa(a7),d1
	sub.w	d1,d0
	cmpi.w	#0x20,d0
	bcc.s	L_004A90
	tst.w	d1
	bpl.s	L_004A88
	neg.w	d1
L_004A88:
	sub.w	d1,0x4(a7)
	moveq	#0x17,d1
	rts
L_004A90:
	st.b	0x4(a7)
L_004A94:
	rts
L_004A96:
	neg.w	d0
	sub.w	d0,0x4(a7)
	muls.w	0xa(a7),d0
	divs.w	0x8(a7),d0
	add.w	d0,d1
	tst.w	d0
	bpl.s	L_004AAC
	neg.w	d0
L_004AAC:
	sub.w	d0,0x6(a7)
	moveq	#0x0,d0
	cmpi.w	#0x18,d1
	bcs.s	L_004A94
	bge.s	L_004A6A
	bra.s	L_004A46
L_004ABC:
	subi.w	#0x1f,d0
	sub.w	d0,0x4(a7)
	muls.w	0xa(a7),d0
	divs.w	0x8(a7),d0
	sub.w	d0,d1
	tst.w	d0
	bpl.s	L_004AD4
	neg.w	d0
L_004AD4:
	sub.w	d0,0x6(a7)
	moveq	#0x1f,d0
	cmpi.w	#0x18,d1
	bcs.s	L_004A94
	bge.s	L_004A6A
	bra.w	L_004A46
	.byte	0x43,0xfa,0x01,0x3c,0x48,0xc4,0x89,0xfc,0x00,0x5a,0x48,0x44,0xd8,0x44,0xd2,0xc4
	.byte	0x34,0x11,0x36,0x29,0x00,0xb4,0xc4,0xc5,0x48,0x42,0xc6,0xc5,0x48,0x43,0x66,0x02
	.byte	0x36,0x05,0x08,0x04,0x00,0x10,0x67,0x04,0xc5,0x43,0x44,0x43,0x08,0x04,0x00,0x11
	.byte	0x66,0x04,0x44,0x42,0x44,0x43,0x44,0x42
; line_done (004B1E): Return.
line_done:
	rts
	.byte	0x61,0xc4
; line_bitmap (004B22): Draw a line (clip_line arguments) into the bitmap a0 with colour masks d6.
line_bitmap:
	bsr.w	clip_line
	bcs.s	line_done
	move.l	#0x800f00f0,d7
	add.w	d1,d1
	add.w	d1,d1
	adda.w	d1,a0
	moveq	#0x7,d1
	and.w	d0,d1
	eor.w	d1,d0
	lsr.w	#0x1,d1
	bcs.s	L_004B42
	swap	d6
	swap	d7
L_004B42:
	adda.w	d1,a0
	lsl.w	#0x2,d0
	adda.w	d0,a0
	add.w	d0,d0
	adda.w	d0,a0
	move.w	d1,d0
	moveq	#0x4,d1
	tst.w	d3
	bpl.s	L_004B58
	neg.w	d1
	neg.w	d3
L_004B58:
	tst.w	d2
	bpl.w	L_004BCA
	beq.w	L_004BBC
	neg.w	d2
	cmp.w	d2,d3
	bhi.s	L_004B92
	move.w	d2,d5
	move.w	d2,d4
	lsr.w	#0x1,d4
L_004B6E:
	and.b	d7,(a0)
	or.b	d6,(a0)
	swap	d6
	swap	d7
	bpl.s	L_004B84
	subq.w	#0x1,a0
	subq.w	#0x1,d0
	bcc.s	L_004B84
	suba.w	#0x5c,a0
	moveq	#0x3,d0
L_004B84:
	sub.w	d3,d4
	bcc.s	L_004B8C
	add.w	d2,d4
	adda.w	d1,a0
L_004B8C:
	dbra	d5,L_004B6E
	rts
L_004B92:
	move.w	d3,d5
	move.w	d3,d4
	lsr.w	#0x1,d4
L_004B98:
	and.b	d7,(a0)
	or.b	d6,(a0)
	adda.w	d1,a0
	sub.w	d2,d4
	bcc.s	L_004BB6
	add.w	d3,d4
	swap	d6
	swap	d7
	bpl.s	L_004BB6
	subq.w	#0x1,a0
	subq.w	#0x1,d0
	bcc.s	L_004BB6
	suba.w	#0x5c,a0
	moveq	#0x3,d0
L_004BB6:
	dbra	d5,L_004B98
	rts
L_004BBC:
	move.w	d3,d5
L_004BBE:
	and.b	d7,(a0)
	or.b	d6,(a0)
	adda.w	d1,a0
	dbra	d5,L_004BBE
	rts
L_004BCA:
	subq.w	#0x4,d0
	cmp.w	d2,d3
	bhi.s	L_004BFA
	move.w	d2,d5
	move.w	d2,d4
	lsr.w	#0x1,d4
L_004BD6:
	and.b	d7,(a0)
	or.b	d6,(a0)
	swap	d6
	swap	d7
	bmi.s	L_004BEC
	addq.w	#0x1,a0
	addq.w	#0x1,d0
	bcc.s	L_004BEC
	adda.w	#0x5c,a0
	moveq	#-4,d0
L_004BEC:
	sub.w	d3,d4
	bcc.s	L_004BF4
	add.w	d2,d4
	adda.w	d1,a0
L_004BF4:
	dbra	d5,L_004BD6
	rts
L_004BFA:
	move.w	d3,d5
	move.w	d3,d4
	lsr.w	#0x1,d4
L_004C00:
	and.b	d7,(a0)
	or.b	d6,(a0)
	adda.w	d1,a0
	sub.w	d2,d4
	bcc.s	L_004C1E
	add.w	d3,d4
	swap	d6
	swap	d7
	bmi.s	L_004C1E
	addq.w	#0x1,a0
	addq.w	#0x1,d0
	bcc.s	L_004C1E
	adda.w	#0x5c,a0
	moveq	#-4,d0
L_004C1E:
	dbra	d5,L_004C00
	rts
	.byte	0x00,0x00,0x04,0x77,0x08,0xef,0x0d,0x65,0x11,0xdb,0x16,0x4f,0x1a,0xc2,0x1f,0x32
	.byte	0x23,0xa0,0x28,0x0c,0x2c,0x74,0x30,0xd8,0x35,0x39,0x39,0x96,0x3d,0xee,0x42,0x41
	.byte	0x46,0x90,0x4a,0xd8,0x4f,0x1b,0x53,0x58,0x57,0x8e,0x5b,0xbe,0x5f,0xe6,0x64,0x06
	.byte	0x68,0x1f,0x6c,0x30,0x70,0x39,0x74,0x38,0x78,0x2f,0x7c,0x1c,0x80,0x00,0x83,0xd9
	.byte	0x87,0xa8,0x8b,0x6d,0x8f,0x27,0x92,0xd5,0x96,0x79,0x9a,0x10,0x9d,0x9b,0xa1,0x1b
	.byte	0xa4,0x8d,0xa7,0xf3,0xab,0x4c,0xae,0x97,0xb1,0xd5,0xb5,0x04,0xb8,0x26,0xbb,0x39
	.byte	0xbe,0x3e,0xc1,0x34,0xc4,0x1b,0xc6,0xf3,0xc9,0xbb,0xcc,0x73,0xcf,0x1b,0xd1,0xb3
	.byte	0xd4,0x3b,0xd6,0xb3,0xd9,0x19,0xdb,0x6f,0xdd,0xb3,0xdf,0xe7,0xe2,0x08,0xe4,0x19
	.byte	0xe6,0x17,0xe8,0x03,0xe9,0xde,0xeb,0xa6,0xed,0x5b,0xee,0xff,0xf0,0x8f,0xf2,0x0d
	.byte	0xf3,0x78,0xf4,0xd0,0xf6,0x15,0xf7,0x46,0xf8,0x65,0xf9,0x70,0xfa,0x67,0xfb,0x4b
	.byte	0xfc,0x1c,0xfc,0xd9,0xfd,0x82,0xfe,0x17,0xfe,0x98,0xff,0x06,0xff,0x60,0xff,0xa6
	.byte	0xff,0xd8,0xff,0xf6,0x00,0x00,0xff,0xf6,0xff,0xd8,0xff,0xa6,0xff,0x60,0xff,0x06
	.byte	0xfe,0x98,0xfe,0x17,0xfd,0x82,0xfc,0xd9,0xfc,0x1c,0xfb,0x4b,0xfa,0x67,0xf9,0x70
	.byte	0xf8,0x65,0xf7,0x46,0xf6,0x15,0xf4,0xd0,0xf3,0x78,0xf2,0x0d,0xf0,0x8f,0xee,0xff
	.byte	0xed,0x5b,0xeb,0xa6,0xe9,0xde,0xe8,0x03,0xe6,0x17,0xe4,0x19,0xe2,0x08,0xdf,0xe7
	.byte	0xdd,0xb3,0xdb,0x6f,0xd9,0x19,0xd6,0xb3,0xd4,0x3b,0xd1,0xb3,0xcf,0x1b,0xcc,0x73
	.byte	0xc9,0xbb,0xc6,0xf3,0xc4,0x1b,0xc1,0x34,0xbe,0x3e,0xbb,0x39,0xb8,0x26,0xb5,0x04
	.byte	0xb1,0xd5,0xae,0x97,0xab,0x4c,0xa7,0xf3,0xa4,0x8d,0xa1,0x1b,0x9d,0x9b,0x9a,0x10
	.byte	0x96,0x79,0x92,0xd5,0x8f,0x27,0x8b,0x6d,0x87,0xa8,0x83,0xd9,0x7f,0xff,0x7c,0x1c
	.byte	0x78,0x2f,0x74,0x38,0x70,0x39,0x6c,0x30,0x68,0x1f,0x64,0x06,0x5f,0xe6,0x5b,0xbe
	.byte	0x57,0x8e,0x53,0x58,0x4f,0x1b,0x4a,0xd8,0x46,0x90,0x42,0x41,0x3d,0xee,0x39,0x96
	.byte	0x35,0x39,0x30,0xd8,0x2c,0x74,0x28,0x0c,0x23,0xa0,0x1f,0x32,0x1a,0xc2,0x16,0x4f
	.byte	0x11,0xdb,0x0d,0x65,0x08,0xef,0x04,0x77
