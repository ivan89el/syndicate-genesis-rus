	.include	"hw.inc"
	.text
	.globl	_MovieInit
	.globl	_MovieShow
	.globl	_MovieOpen
	.globl	_MovieStep
	.globl	movie_init
	.globl	movie_show
	.globl	movie_open
	.globl	movie_step
	.globl	movie_key_frame
	.globl	movie_delta_frame
; _MovieInit (004D8C): C: MovieInit() -> movie_init.
_MovieInit:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	movie_init
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _MovieShow (004D9A): C: MovieShow() -> movie_show.
_MovieShow:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	movie_show
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _MovieOpen (004DA8): C: MovieOpen(movie) -> movie_open.
_MovieOpen:
	movea.l	0x4(a7),a1
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	movie_open
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _MovieStep (004DBA): C: MovieStep() -> movie_step: frame number, -1 at the end.
_MovieStep:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	movie_step
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; movie_init (004DC8): Set up the movie screen on plane B: reserve 0x400 tiles (_screen_tile_base), map
; two copies of a 32x16-cell picture (tiles numbered down the columns, the second copy 0x200 tiles on
; and 32 rows lower) for double buffering.
movie_init:
	moveq	#0x1,d0
	bsr.w	clear_plane_buf
	move.w	#0x400,d0
	bsr.w	vram_alloc
	move.w	d0,_screen_tile_base.l
	lea	_tile_buf2+0x148.l,a0
	addi.w	#0x4000,d0
	moveq	#0x1f,d2
L_004DE8:
	moveq	#0xf,d1
L_004DEA:
	move.w	d0,(a0)
	addq.w	#0x1,d0
	adda.w	#0x50,a0
	dbra	d1,L_004DEA
	suba.w	#0x4fe,a0
	dbra	d2,L_004DE8
	moveq	#0x1,d0
	bsr.w	upload_plane
	lea	_tile_buf2+0x148.l,a0
	move.w	#0x4200,d0
	add.w	_screen_tile_base.l,d0
	moveq	#0x1f,d2
L_004E16:
	moveq	#0xf,d1
L_004E18:
	move.w	d0,(a0)
	addq.w	#0x1,d0
	adda.w	#0x50,a0
	dbra	d1,L_004E18
	suba.w	#0x4fe,a0
	dbra	d2,L_004E16
	move.w	#0x4000,d1
	lea	_tile_buf2.l,a1
	or.w	_plane_b_attr.w,d1
	move.w	_plane_pitch.w,d5
	move.w	d5,d0
	lsl.w	#0x5,d0
	add.w	d0,d1
	moveq	#0x18,d6
	moveq	#0x28,d2
	bsr.w	dma_plane_rows
	rts
; movie_show (004E4E): Copy the frame bitmap (_objects, 512 tiles) to the copy not on screen and flip
; _vscroll_b by 256 lines so it shows from the next VBlank.
movie_show:
	move.w	_screen_tile_base.l,d3
	bchg.b	#0x0,_vscroll_b.w
	bne.s	L_004E60
	addi.w	#0x200,d3
L_004E60:
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	ext.l	d3
	lsl.l	#0x7,d3
	lsr.w	#0x2,d3
	ori.w	#0x4000,d3
	swap	d3
	move.l	d3,(a0)
	subq.w	#0x4,a0
	lea	_objects.l,a1
	move.w	#0x7f,d2
L_004E84:
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	move.l	(a1)+,(a0)
	dbra	d2,L_004E84
	rts
; movie_open (004ECA): Start movie a1 (long length, then data): _movie_end, unpack the first frame into
; _objects, _movie_ptr = next frame, _movie_frame = 0.
movie_open:
	move.l	(a1)+,d0
	add.l	a1,d0
	move.l	d0,_movie_end.l
	bsr.w	movie_key_frame
	move.l	a1,d0
	addq.l	#0x1,d0
	andi.b	#0xfe,d0
	move.l	d0,_movie_ptr.l
	clr.w	_movie_frame.l
	rts
; movie_step (004EEE): Decode the next frame into _objects: 0xFFFF = full frame (LZSS), else a delta
; frame. Out: d0 = frame number, -1 after the last.
movie_step:
	movea.l	_movie_ptr.l,a0
	cmpa.l	_movie_end.l,a0
	bcc.s	L_004F36
	cmpi.w	#0xffff,(a0)
	bne.s	L_004F0E
	lea	0x2(a0),a1
	bsr.w	movie_key_frame
	move.l	a1,d0
	bra.s	L_004F1C
L_004F0E:
	movea.l	a0,a1
	lea	_objects.l,a2
	bsr.w	movie_delta_frame
	move.l	a1,d0
L_004F1C:
	addq.l	#0x1,d0
	andi.b	#0xfe,d0
	move.l	d0,_movie_ptr.l
	addq.w	#0x1,_movie_frame.l
	move.w	_movie_frame.l,d0
	rts
L_004F36:
	moveq	#-1,d0
	rts
; movie_key_frame (004F3A): Unpack the full frame a1 (word length, LZSS) into _objects.
movie_key_frame:
	lea	_objects.l,a2
	moveq	#0x0,d0
	move.w	(a1)+,d0
	bra.w	unpack
; movie_delta_frame (004F48): Apply delta frame a1 (word start offset, word length, then LZSS-coded
; bytes) to a2: decoded bytes are XORed into the frame, except that after a decoded 0 the next decoded
; byte is a count of bytes left unchanged.
movie_delta_frame:
	movem.l	d4-d5/a4,-(a7)
	lea	_grid.l,a3
	moveq	#0x0,d0
	move.w	(a1)+,d0
	adda.l	d0,a2
	movea.w	(a1)+,a4
	adda.l	a1,a4
	move.w	#0xfee,d3
	moveq	#0x0,d5
	move.w	#0xfff,d2
L_004F66:
	lsr.w	#0x1,d5
	btst	#0x8,d5
	bne.s	L_004F7A
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	moveq	#-1,d5
	move.b	d4,d5
L_004F7A:
	btst	#0x0,d5
	beq.s	L_004F96
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	beq.s	L_004FE8
	eor.b	d4,(a2)+
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	bra.s	L_004F66
L_004F96:
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d0
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d1
	lsl.w	#0x4,d4
	move.b	d0,d4
	move.w	d4,d0
	andi.w	#0xf,d1
	addq.w	#0x2,d1
L_004FB6:
	move.b	0(a3,d0.w),d4
	beq.s	L_004FD6
	addq.w	#0x1,d0
	and.w	d2,d0
	eor.b	d4,(a2)+
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	dbra	d1,L_004FB6
	bra.s	L_004F66
L_004FD0:
	movem.l	(a7)+,d4-d5/a4
	rts
L_004FD6:
	addq.w	#0x1,d0
	and.w	d2,d0
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	dbra	d1,L_005040
	bra.s	L_004FF0
L_004FE8:
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
L_004FF0:
	lsr.w	#0x1,d5
	btst	#0x8,d5
	bne.s	L_005004
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	moveq	#-1,d5
	move.b	d4,d5
L_005004:
	btst	#0x0,d5
	beq.s	L_005020
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	adda.w	d4,a2
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	bra.w	L_004F66
L_005020:
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d0
	cmpa.l	a4,a1
	bcc.s	L_004FD0
	moveq	#0x0,d4
	move.b	(a1)+,d4
	move.b	d4,d1
	lsl.w	#0x4,d4
	move.b	d0,d4
	move.w	d4,d0
	andi.w	#0xf,d1
	addq.w	#0x2,d1
L_005040:
	clr.w	d4
	move.b	0(a3,d0.w),d4
	addq.w	#0x1,d0
	and.w	d2,d0
	adda.w	d4,a2
	move.b	d4,0(a3,d3.w)
	addq.w	#0x1,d3
	and.w	d2,d3
	dbra	d1,L_004FB6
	bra.w	L_004F66
