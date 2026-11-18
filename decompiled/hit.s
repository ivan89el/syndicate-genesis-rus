	.include	"hw.inc"
	.text
	.globl	scanner_shape_colours
	.globl	scanner_mark_cell
	.globl	L_008472
	.globl	L_0084A0
	.globl	scanner_overlay
	.globl	L_008658
	.globl	_UploadMessage
	.globl	_HitArea
	.globl	hit_area_list
	.globl	_HitTest
	.globl	hit_test_list
	.globl	hit_person
	.globl	_FindAt
	.globl	find_at_list
	.globl	_FindAgentAhead
	.globl	agent_ahead_list
	.globl	_VehicleNearPos
	.globl	vehicle_near_list
	.globl	vehicle_near_list2
	.globl	_PersonNear
	.globl	person_near_list
	.globl	person_near_list2
; scanner_mark_cell (008464): (Part of _UpdateScanner.) Mark the scanner cell's second nibble with
; colour 1.
scanner_mark_cell:
	andi.b	#0xf,0x4(a5)
	ori.b	#0x10,0x4(a5)
	bra.s	L_0084A0
L_008472:
	btst.b	#0x4,_anim_ticks+1.w
	beq.s	L_00847C
	addq.w	#0x2,d3
L_00847C:
	.word	0x103b,0x30ce	; move.b $844c(pc, d3.w), d0
	.word	0x163b,0x30cb	; move.b $844d(pc, d3.w), d3
	moveq	#-16,d1
	and.b	d1,(a6)
	or.b	d0,(a6)
	and.b	d1,0x4(a6)
	or.b	d0,0x4(a6)
	moveq	#0xf,d1
	and.b	d1,(a5)
	or.b	d3,(a5)
	and.b	d1,0x4(a5)
	or.b	d3,0x4(a5)
L_0084A0:
	movea.l	a5,a6
	addq.w	#0x1,a5
	moveq	#0x3,d3
	and.w	d4,d3
	bne.s	L_0084AE
	adda.w	#0x5c,a5
L_0084AE:
	addq.w	#0x2,a4
	addq.w	#0x1,d6
	dbra	d4,L_0082AE
	subi.w	#0x1e,d6
	addq.w	#0x1,d7
	adda.w	#0x84,a4
	lea	-0x17c(a5),a6
	dbra	d5,L_008294
; scanner_overlay (0084C8): (Part of _UpdateScanner.) The cross lines through the centre, the pointer to
; _objective_pos (a moving dash along its direction while it is farther than the pulse), rings for
; _hud_near, then queue the DMA of _scanner_buf and clear _scanner_busy.
scanner_overlay:
	addq.w	#0x2,a7
	moveq	#0x10,d0
	sub.w	_scanner_dx.w,d0
	moveq	#0x0,d1
	moveq	#0x0,d2
	moveq	#0x18,d3
	move.l	#0xc0000c,d6
	lea	_scanner_buf.w,a0
	bsr.w	line_bitmap
	moveq	#0x0,d0
	moveq	#0xc,d1
	sub.w	_scanner_dy.w,d1
	moveq	#0x20,d2
	moveq	#0x0,d3
	move.l	#0xc0000c,d6
	lea	_scanner_buf.w,a0
	bsr.w	line_bitmap
	tst.w	_hud_pointer.w
	bmi.w	L_0085A0
	moveq	#0x0,d6
	moveq	#0x0,d7
	move.b	_objective_pos.w,d6
	move.b	_objective_pos+2.w,d7
	sub.w	_scanner_x.w,d6
	sub.w	_scanner_y.w,d7
	movem.w	d6-d7,-(a7)
	bsr.w	_Angle
	addq.w	#0x4,a7
	moveq	#0x0,d5
	move.b	d0,d5
	moveq	#0x7c,d4
	and.w	_anim_ticks.w,d4
	lsr.w	#0x2,d4
	muls.w	d6,d6
	muls.w	d7,d7
	add.l	d6,d7
	move.w	d4,d6
	muls.w	d6,d6
	cmp.l	d7,d6
	bhi.s	L_0085A0
	lea	L_00575C(pc),a0
	adda.w	d5,a0
	adda.w	d5,a0
	move.w	(a0),d2
	muls.w	d4,d2
	asr.l	#0x8,d2
	move.w	0x220(a0),d3
	muls.w	d4,d3
	asr.l	#0x8,d3
	moveq	#0x10,d0
	moveq	#0xc,d1
	sub.w	_scanner_dx.w,d0
	sub.w	_scanner_dy.w,d1
	add.w	d2,d0
	add.w	d3,d1
	asr.w	#0x1,d4
	subi.b	#0x40,d5
	lea	L_00575C(pc),a0
	adda.w	d5,a0
	adda.w	d5,a0
	move.w	(a0),d2
	muls.w	d4,d2
	asr.l	#0x8,d2
	move.w	0x220(a0),d3
	muls.w	d4,d3
	asr.l	#0x8,d3
	sub.w	d2,d0
	sub.w	d3,d1
	add.w	d2,d2
	add.w	d3,d3
	move.w	#0x8000,d6
	move.b	_hud_pointer+1.w,d6
	lsl.b	#0x4,d6
	swap	d6
	move.w	_hud_pointer.w,d6
	lea	_scanner_buf.w,a0
	bsr.w	line_bitmap
L_0085A0:
	tst.w	_hud_near.w
	bmi.w	L_008642
	moveq	#0x0,d0
	moveq	#0x0,d1
	move.b	_objective_pos.w,d0
	move.b	_objective_pos+2.w,d1
	sub.w	_scanner_x.w,d0
	sub.w	_scanner_y.w,d1
	sub.w	_scanner_dx.w,d0
	sub.w	_scanner_dy.w,d1
	addi.w	#0x10,d0
	addi.w	#0xc,d1
	moveq	#0x30,d4
	and.w	_anim_ticks.w,d4
	lsr.w	#0x4,d4
	addq.w	#0x1,d4
	move.w	#0x8000,d6
	move.b	_hud_near+1.w,d6
	lsl.b	#0x4,d6
	swap	d6
	move.w	_hud_near.w,d6
	move.w	#0xe0,-(a7)
	movem.w	d0-d1/d4,-(a7)
	add.w	d4,d1
	move.w	d1,-(a7)
	move.w	d0,-(a7)
	lea	L_00575C(pc),a2
	lea	L_00597C(pc),a3
	lea	_scanner_buf.w,a4
	movea.l	d6,a6
L_008602:
	movem.w	0x8(a7),d4-d5
	add.w	d5,d5
	move.w	0(a2,d5.w),d2
	muls.w	d4,d2
	asr.l	#0x8,d2
	move.w	0(a3,d5.w),d3
	muls.w	d4,d3
	asr.l	#0x8,d3
	lea	0x6(a7),a0
	add.w	(a0),d3
	add.w	-(a0),d2
	move.w	-(a0),d1
	move.w	(a7),d0
	move.w	d2,(a7)
	move.w	d3,(a0)
	sub.w	d0,d2
	sub.w	d1,d3
	movea.l	a4,a0
	move.l	a6,d6
	bsr.w	line_bitmap
	subi.b	#0x20,0xb(a7)
	bcc.s	L_008602
	adda.w	#0xc,a7
L_008642:
	lea	_scanner_buf.w,a1
	move.l	#0x827a80,d1
	move.w	#0xc0,d2
	bsr.w	dma_queue_add
	clr.b	_scanner_busy.w
L_008658:
	tst.w	_combat_music.w
	bpl.s	L_008664
	move.w	#0xc8,_combat_music.w
L_008664:
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; scanner_shape_colours (): Scanner colour pairs by map tile shape (two tables of 0x2A).
scanner_shape_colours:
	.byte	0xff,0x4f,0x4f,0x4f,0x4f,0x4f,0x3f,0x3f,0x3f,0x3f,0x3f,0x6f,0x6f,0x6f,0x6f,0x6f
	.byte	0x6f,0x8f,0x8f,0x8f,0x8f,0x8f,0x6f,0x6f,0x6f,0x6f,0xff,0xff,0xff,0xff,0x4f,0x4f
	.byte	0x4f,0x4f,0xff,0xff,0xff,0xff,0x3f,0x3f,0x3f,0x3f,0xff,0xf4,0xf4,0xf4,0xf4,0xf4
	.byte	0xf3,0xf3,0xf3,0xf3,0xf3,0xf6,0xf6,0xf6,0xf6,0xf6,0xf6,0xf8,0xf8,0xf8,0xf8,0xf8
	.byte	0xf6,0xf6,0xf6,0xf6,0xff,0xff,0xff,0xff,0xf4,0xf4,0xf4,0xf4,0xff,0xff,0xff,0xff
	.byte	0xf3,0xf3,0xf3,0xf3
; _UploadMessage (0086BE): C: UploadMessage(): when _message_dirty, write the 30 characters of
; _message_buf to the message cells (VRAM 0xED80) from the font at ROM 0x30CC (from ','; below it a
; blank cell).
_UploadMessage:
	clr.w	_hud_msg.l
	tst.b	_message_dirty.w
	beq.w	L_008758
	move.l	a2,-(a7)
	bset.b	#0x7,_vbl_refresh.w
	lea	0xc00004.l,a0
	move.w	#0x8f02,(a0)
	move.l	#0x6d800003,(a0)
	subq.w	#0x4,a0
	lea	_message_buf.l,a1
	moveq	#0x1d,d1
L_0086EE:
	moveq	#0x0,d0
	move.b	(a1)+,d0
	subi.b	#0x2c,d0
	bpl.s	L_00870C
	moveq	#-1,d0
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	move.l	d0,(a0)
	bra.s	L_008724
L_00870C:
	lea	0x30cc.w,a2
	lsl.w	#0x5,d0
	adda.w	d0,a2
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
	move.l	(a2)+,(a0)
L_008724:
	dbra	d1,L_0086EE
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_008750
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_00874C
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_00874C:
	movem.l	(a7)+,d0-d7/a0-a6
L_008750:
	clr.b	_message_dirty.w
	movem.l	(a7)+,a2
L_008758:
	rts
; _HitArea (00875A): C: HitArea(src, x, y, r, events): OR events into every object in the 3x3 tiles
; around (x, y) - r that lies within 0x40 + r (vehicles 0x80 + r): people (not hidden or dead, flags
; 0x90) and items of type 0xC (not carried); people get the attacker (src's owner when src is an effect)
; and the direction from src. The squad and its followers are not hit by the squad's effects. Returns
; non-zero if anything was hit.
_HitArea:
	movem.l	d3/a2-a3,-(a7)
	clr.w	-(a7)
	lea	0x16(a7),a0
	moveq	#0x5d,d2
	move.w	0x1a(a7),d3
	sub.w	d3,(a0)
	moveq	#0x0,d0
	move.b	(a0)+,d0
	addq.w	#0x1,a0
	subq.b	#0x1,d0
	cmp.b	d2,d0
	bhi.s	L_0087E0
	sub.w	d3,(a0)
	moveq	#0x0,d1
	move.b	(a0),d1
	subq.b	#0x1,d1
	cmp.b	d2,d1
	bhi.s	L_0087E0
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a3
	movea.l	0x12(a7),a2
	move.w	(a1)+,d3
	beq.s	L_0087A8
	bsr.s	hit_area_list
L_0087A8:
	move.w	(a1)+,d3
	beq.s	L_0087AE
	bsr.s	hit_area_list
L_0087AE:
	move.w	(a1)+,d3
	beq.s	L_0087B4
	bsr.s	hit_area_list
L_0087B4:
	adda.w	#0xba,a1
	move.w	(a1)+,d3
	beq.s	L_0087BE
	bsr.s	hit_area_list
L_0087BE:
	move.w	(a1)+,d3
	beq.s	L_0087C4
	bsr.s	hit_area_list
L_0087C4:
	move.w	(a1)+,d3
	beq.s	L_0087CA
	bsr.s	hit_area_list
L_0087CA:
	adda.w	#0xba,a1
	move.w	(a1)+,d3
	beq.s	L_0087D4
	bsr.s	hit_area_list
L_0087D4:
	move.w	(a1)+,d3
	beq.s	L_0087DA
	bsr.s	hit_area_list
L_0087DA:
	move.w	(a1)+,d3
	beq.s	L_0087E0
	bsr.s	hit_area_list
L_0087E0:
	move.w	(a7)+,d0
	movem.l	(a7)+,d3/a2-a3
	rts
; hit_area_list (0087E8): HitArea for the object list starting at d3, by kind (hit_area_kinds).
hit_area_list:
	btst.b	#0x4,0x9(a3,d3.w)
	bne.s	L_00880C
	moveq	#0x0,d0
	move.b	0x16(a3,d3.w),d0
	add.b	d0,d0
	move.w	hit_area_kinds(pc,d0.w),d0
	jmp	hit_area_kinds(pc,d0.w)
; hit_area_kinds (008800): By kind: none, person, vehicle, none, item, static.
hit_area_kinds:
	.word	L_00880C-hit_area_kinds
	.word	L_008814-hit_area_kinds
	.word	L_0088F4-hit_area_kinds
	.word	L_00880C-hit_area_kinds
	.word	L_008948-hit_area_kinds
	.word	L_008998-hit_area_kinds
L_00880C:
	move.w	0(a3,d3.w),d3
	bne.s	hit_area_list
	rts
L_008814:
	lea	0(a3,d3.w),a0
	move.w	#0x90,d0
	and.w	0x8(a0),d0
	bne.s	L_00880C
	moveq	#0x40,d2
	add.w	0x1e(a7),d2
	movem.w	0x4(a0),d0-d1
	sub.w	d2,d0
	cmp.w	0x1a(a7),d0
	bhi.s	L_00880C
	sub.w	d2,d1
	cmp.w	0x1c(a7),d1
	bhi.s	L_00880C
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x1a(a7),d0
	bcs.s	L_00880C
	add.w	d2,d1
	cmp.w	0x1c(a7),d1
	bcs.s	L_00880C
	move.w	0x40(a0),d0
	beq.s	L_008864
	cmpi.b	#0x11,0x17(a3,d0.w)
	bne.s	L_008864
	tst.w	0x12(a3,d0.w)
	bpl.s	L_00880C
L_008864:
	cmpi.b	#0x3,0x16(a2)
	bne.s	L_0088B0
	move.w	0x1a(a2),d2
	cmp.w	d2,d3
	beq.s	L_00880C
	moveq	#-128,d0
	and.b	0x21(a7),d0
	bne.s	L_0088AC
	moveq	#0x8,d0
	cmp.b	0x19(a3,d2.w),d0
	bne.s	L_008898
	cmp.b	0x19(a0),d0
	beq.s	L_00880C
	move.w	0x20(a0),d0
	beq.s	L_008898
	cmpi.w	#0x162,d0
	bcs.w	L_00880C
L_008898:
	move.w	0x20(a3,d2.w),d0
	beq.s	L_0088AC
	move.w	#0x162,d1
	cmp.w	d3,d1
	bhi.s	L_0088F0
	cmp.w	0x20(a0),d1
	bhi.s	L_0088F0
L_0088AC:
	move.w	d2,0x14(a3,d3.w)
L_0088B0:
	move.w	0x20(a7),d1
	or.w	d1,0xa(a0)
	st.b	0x5(a7)
	cmpi.b	#0x2,0x16(a2)
	beq.s	L_0088E4
	movem.w	0x4(a0),d0-d1
	sub.w	0x4(a2),d0
	sub.w	0x6(a2),d1
	movem.w	d0-d1,-(a7)
	bsr.w	_Angle
	addq.w	#0x4,a7
	move.b	d0,0x57(a3,d3.w)
	bra.w	L_00880C
L_0088E4:
	move.b	0x18(a2),0x57(a0)
	move.w	0x1a(a2),0x14(a0)
L_0088F0:
	bra.w	L_00880C
L_0088F4:
	move.w	#0x80,d2
	add.w	0x1e(a7),d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x1a(a7),d0
	bhi.s	L_008944
	sub.w	d2,d1
	cmp.w	0x1c(a7),d1
	bhi.s	L_008944
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x1a(a7),d0
	bcs.s	L_008944
	add.w	d2,d1
	cmp.w	0x1c(a7),d1
	bcs.s	L_008944
	tst.w	0x26(a3,d3.w)
	bne.s	L_008944
	move.w	0x20(a7),d1
	or.w	d1,0xa(a3,d3.w)
	st.b	0x5(a7)
	cmpi.b	#0x3,0x16(a2)
	bne.s	L_008944
	move.w	0x1a(a2),0x14(a3,d3.w)
L_008944:
	bra.w	L_00880C
L_008948:
	cmpi.b	#0xc,0x17(a3,d3.w)
	bne.w	L_00880C
	tst.w	0x1c(a3,d3.w)
	bne.w	L_00880C
	moveq	#0x40,d2
	add.w	0x1e(a7),d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x1a(a7),d0
	bhi.s	L_008994
	sub.w	d2,d1
	cmp.w	0x1c(a7),d1
	bhi.s	L_008994
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x1a(a7),d0
	bcs.s	L_008994
	add.w	d2,d1
	cmp.w	0x1c(a7),d1
	bcs.s	L_008994
	move.w	0x20(a7),d1
	or.w	d1,0xa(a3,d3.w)
	st.b	0x5(a7)
L_008994:
	bra.w	L_00880C
L_008998:
	moveq	#0x0,d0
	move.b	0x17(a3,d3.w),d0
	add.b	d0,d0
	move.w	hit_area_statics(pc,d0.w),d0
	jmp	hit_area_statics(pc,d0.w)
; hit_area_statics (0089A8): By static type: 1 and 0xC test the box around _cursor, the rest none.
hit_area_statics:
	.word	L_0089FE-hit_area_statics
	.word	L_008A02-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_008A40-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
	.word	L_0089FE-hit_area_statics
L_0089FE:
	bra.w	L_00880C
L_008A02:
	moveq	#0x40,d2
	add.w	0x1e(a7),d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_0089FE
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_0089FE
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_0089FE
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_0089FE
	move.w	0x20(a7),d1
	or.w	d1,0xa(a3,d3.w)
	st.b	0x5(a7)
	bra.w	L_00880C
L_008A40:
	move.w	#0x80,d2
	add.w	0x1e(a7),d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_0089FE
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_0089FE
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_0089FE
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_0089FE
	move.w	0x20(a7),d1
	or.w	d1,0xa(a3,d3.w)
	st.b	0x5(a7)
	bra.w	L_00880C
; _HitTest (008A80): C: HitTest(src, events): hit the objects in the 2x2 tiles at _cursor: people within
; 0x80 (one hp, a dodge chance by stats bits 5-6: hit_dodge), vehicles within 0xC0 (not src's, not
; trains), type 0xC items within 0x80, statics of type 1 (0x80) and 0xC (0xC0); hit objects get events,
; attacker and hp - 1. Returns non-zero if anything was hit.
_HitTest:
	lea	_cursor.w,a0
	moveq	#0x5e,d2
	moveq	#0x0,d0
	move.b	(a0)+,d0
	tst.b	(a0)+
	bmi.s	L_008A90
	subq.b	#0x1,d0
L_008A90:
	cmp.b	d2,d0
	bhi.s	L_008AA2
	moveq	#0x0,d1
	move.b	(a0)+,d1
	tst.b	(a0)+
	bmi.s	L_008A9E
	subq.b	#0x1,d1
L_008A9E:
	cmp.b	d2,d1
	bls.s	L_008AA6
L_008AA2:
	moveq	#0x0,d0
	rts
L_008AA6:
	movem.l	d3/a2-a3,-(a7)
	clr.w	-(a7)
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a3
	movea.l	0x12(a7),a2
	move.w	(a1)+,d3
	beq.s	L_008AD0
	bsr.s	hit_test_list
L_008AD0:
	move.w	(a1)+,d3
	beq.s	L_008AD6
	bsr.s	hit_test_list
L_008AD6:
	adda.w	#0xbc,a1
	move.w	(a1)+,d3
	beq.s	L_008AE0
	bsr.s	hit_test_list
L_008AE0:
	move.w	(a1)+,d3
	beq.s	L_008AE6
	bsr.s	hit_test_list
L_008AE6:
	move.w	(a7)+,d0
	movem.l	(a7)+,d3/a2-a3
	rts
; hit_test_list (008AEE): HitTest for the object list starting at d3, by kind (hit_test_kinds).
hit_test_list:
	btst.b	#0x4,0x9(a3,d3.w)
	bne.s	L_008B12
	moveq	#0x0,d0
	move.b	0x16(a3,d3.w),d0
	add.b	d0,d0
	move.w	hit_test_kinds(pc,d0.w),d0
	jmp	hit_test_kinds(pc,d0.w)
; hit_test_kinds (008B06): By kind: none, person, vehicle, none, item, static.
hit_test_kinds:
	.word	L_008B12-hit_test_kinds
	.word	L_008B1A-hit_test_kinds
	.word	L_008BF2-hit_test_kinds
	.word	L_008B12-hit_test_kinds
	.word	L_008C46-hit_test_kinds
	.word	L_008C94-hit_test_kinds
L_008B12:
	move.w	0(a3,d3.w),d3
	bne.s	hit_test_list
	rts
L_008B1A:
	lea	0(a3,d3.w),a0
	move.w	#0x90,d0
	and.w	0x8(a0),d0
	bne.s	L_008B12
	move.w	#0x80,d2
	movem.w	0x4(a0),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_008B12
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_008B12
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_008B12
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_008B12
	move.w	0x1a(a2),d2
	cmp.w	d2,d3
	beq.s	L_008B12
	move.w	0x40(a0),d0
	beq.s	L_008B76
	cmpi.b	#0x11,0x17(a3,d0.w)
	bne.s	L_008B76
	tst.w	0x12(a3,d0.w)
	bmi.s	L_008B76
	st.b	0x5(a7)
L_008B74:
	bra.s	L_008B12
L_008B76:
	moveq	#0x8,d0
	cmp.b	0x19(a3,d2.w),d0
	bne.s	L_008B90
	cmp.b	0x19(a0),d0
	beq.s	L_008B12
	move.w	0x20(a0),d0
	beq.s	L_008B90
	cmpi.w	#0x162,d0
	bcs.s	L_008B12
L_008B90:
	move.w	0x20(a3,d2.w),d0
	bne.s	L_008BAA
	moveq	#0xc,d1
	and.w	0x1a(a0),d1
	beq.s	L_008BB8
	moveq	#0xc,d1
	and.w	0x1a(a3,d2.w),d1
	beq.s	L_008BB8
	bra.w	L_008B12
L_008BAA:
	move.w	#0x162,d1
	cmp.w	d3,d1
	bhi.s	L_008B74
	cmp.w	0x20(a0),d1
	bhi.s	L_008B74
L_008BB8:
	move.w	d2,0x14(a3,d3.w)
	moveq	#0x60,d1
	and.w	0x38(a0),d1
	beq.s	hit_person
	lsr.w	#0x5,d1
	bsr.w	_RandomStep
	cmp.b	hit_dodge(pc,d1.w),d0
	bls.s	hit_person
	bra.w	L_008B12
; hit_dodge (008BD4): Chance (out of 255) that a shot hits, by stats bits 5-6.
hit_dodge:
	.byte	0xff,0x7f,0x3f,0x2a
; hit_person (008BD8): Take one hp from person a0, give it the events and src's direction.
hit_person:
	subq.w	#0x1,0x12(a0)
	move.w	0x1a(a7),d1
	or.w	d1,0xa(a0)
	move.b	0x18(a2),0x57(a0)
	st.b	0x5(a7)
	bra.w	L_008B12
L_008BF2:
	move.w	#0xc0,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_008C42
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_008C42
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_008C42
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_008C42
	move.w	0x1a(a2),d0
	cmp.w	0x1a(a3,d3.w),d0
	beq.s	L_008C42
	tst.w	0x26(a3,d3.w)
	bne.s	L_008C42
	move.w	0x1a(a7),d1
	or.w	d1,0xa(a3,d3.w)
	move.w	d0,0x14(a3,d3.w)
	subq.w	#0x1,0x12(a3,d3.w)
	st.b	0x5(a7)
L_008C42:
	bra.w	L_008B12
L_008C46:
	cmpi.b	#0xc,0x17(a3,d3.w)
	bne.w	L_008B12
	tst.w	0x1c(a3,d3.w)
	bne.w	L_008B12
	move.w	#0x80,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_008C90
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_008C90
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_008C90
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_008C90
	move.w	0x1a(a7),d1
	or.w	d1,0xa(a3,d3.w)
	st.b	0x5(a7)
L_008C90:
	bra.w	L_008B12
L_008C94:
	moveq	#0x0,d0
	move.b	0x17(a3,d3.w),d0
	add.b	d0,d0
	move.w	hit_test_statics(pc,d0.w),d0
	jmp	hit_test_statics(pc,d0.w)
; hit_test_statics (008CA4): By static type: 1 within 0x80, 0xC within 0xC0, the rest none.
hit_test_statics:
	.word	L_008CFA-hit_test_statics
	.word	L_008CFE-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008D3E-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
	.word	L_008CFA-hit_test_statics
L_008CFA:
	bra.w	L_008B12
L_008CFE:
	move.w	#0x80,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_008CFA
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_008CFA
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_008CFA
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_008CFA
	move.w	0x1a(a7),d1
	or.w	d1,0xa(a3,d3.w)
	subq.w	#0x1,0x12(a3,d3.w)
	st.b	0x5(a7)
	bra.w	L_008B12
L_008D3E:
	move.w	#0xc0,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bhi.s	L_008CFA
	sub.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bhi.s	L_008CFA
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	_cursor_x.w,d0
	bcs.s	L_008CFA
	add.w	d2,d1
	cmp.w	_cursor_y.w,d1
	bcs.s	L_008CFA
	move.w	0x1a(a7),d1
	or.w	d1,0xa(a3,d3.w)
	subq.w	#0x1,0x12(a3,d3.w)
	st.b	0x5(a7)
	bra.w	L_008B12
; _FindAt (008D7E): C: FindAt(src, x, y): first object in the 2x2 tiles at (x, y) that src can target: a
; person within 0x80 (not hidden or dead, not a squad member or follower when src is the player's), a
; vehicle within 0xC0 (not src's own, not a train), a type 0xC item within 0x80, a static of type 1
; (0x80) or 0xC (0xC0). Returns it, or 0.
_FindAt:
	lea	0x8(a7),a0
	moveq	#0x5e,d2
	moveq	#0x0,d0
	move.b	(a0)+,d0
	tst.b	(a0)+
	bmi.s	L_008D8E
	subq.b	#0x1,d0
L_008D8E:
	cmp.b	d2,d0
	bhi.s	L_008DA0
	moveq	#0x0,d1
	move.b	(a0)+,d1
	tst.b	(a0)+
	bmi.s	L_008D9C
	subq.b	#0x1,d1
L_008D9C:
	cmp.b	d2,d1
	bls.s	L_008DA4
L_008DA0:
	moveq	#0x0,d0
	rts
L_008DA4:
	movem.l	d3/a2-a3,-(a7)
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a3
	movea.l	0x10(a7),a2
	move.w	(a1)+,d3
	beq.s	L_008DCC
	bsr.s	find_at_list
L_008DCC:
	move.w	(a1)+,d3
	beq.s	L_008DD2
	bsr.s	find_at_list
L_008DD2:
	adda.w	#0xbc,a1
	move.w	(a1)+,d3
	beq.s	L_008DDC
	bsr.s	find_at_list
L_008DDC:
	move.w	(a1)+,d3
	beq.s	L_008DE2
	bsr.s	find_at_list
L_008DE2:
	suba.l	a0,a0
	movem.l	(a7)+,d3/a2-a3
	rts
; find_at_list (008DEA): FindAt for the object list starting at d3, by kind (find_at_kinds).
find_at_list:
	btst.b	#0x4,0x9(a3,d3.w)
	bne.s	L_008E1A
	moveq	#0x0,d0
	move.b	0x16(a3,d3.w),d0
	add.b	d0,d0
	move.w	find_at_kinds(pc,d0.w),d0
	jmp	find_at_kinds(pc,d0.w)
; find_at_kinds (008E02): By kind: none, person, vehicle, none, item, static.
find_at_kinds:
	.word	L_008E1A-find_at_kinds
	.word	L_008E22-find_at_kinds
	.word	L_008E8E-find_at_kinds
	.word	L_008E1A-find_at_kinds
	.word	L_008ED2-find_at_kinds
	.word	L_008F18-find_at_kinds
; find_at_found (008E0E): Return object d3.
find_at_found:
	lea	0(a3,d3.w),a0
L_008E12:
	addq.w	#0x4,a7
	movem.l	(a7)+,d3/a2-a3
	rts
L_008E1A:
	move.w	0(a3,d3.w),d3
	bne.s	find_at_list
	rts
L_008E22:
	lea	0(a3,d3.w),a0
	move.w	#0x90,d0
	and.w	0x8(a0),d0
	bne.s	L_008E1A
	moveq	#0x8,d0
	cmp.b	0x19(a2),d0
	bne.s	L_008E4A
	cmp.b	0x19(a0),d0
	beq.s	L_008E1A
	move.w	0x20(a0),d0
	beq.s	L_008E4A
	cmpi.w	#0x162,d0
	bcs.s	L_008E1A
L_008E4A:
	tst.w	0x20(a2)
	bne.s	L_008E60
	moveq	#0xc,d1
	and.w	0x1a(a0),d1
	beq.s	L_008E60
	moveq	#0xc,d1
	and.w	0x1a(a2),d1
	bne.s	L_008E1A
L_008E60:
	move.w	#0x80,d2
	movem.w	0x4(a0),d0-d1
	sub.w	d2,d0
	cmp.w	0x18(a7),d0
	bhi.s	L_008E1A
	sub.w	d2,d1
	cmp.w	0x1a(a7),d1
	bhi.s	L_008E1A
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x18(a7),d0
	bcs.s	L_008E1A
	add.w	d2,d1
	cmp.w	0x1a(a7),d1
	bcs.s	L_008E1A
	bra.s	L_008E12
L_008E8E:
	move.w	#0xc0,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x18(a7),d0
	bhi.s	L_008ECE
	sub.w	d2,d1
	cmp.w	0x1a(a7),d1
	bhi.s	L_008ECE
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x18(a7),d0
	bcs.s	L_008ECE
	add.w	d2,d1
	cmp.w	0x1a(a7),d1
	bcs.s	L_008ECE
	move.l	a2,d0
	sub.l	a3,d0
	cmp.w	0x1a(a3,d3.w),d0
	beq.s	L_008ECE
	tst.w	0x26(a3,d3.w)
	bne.s	L_008ECE
	bra.w	find_at_found
L_008ECE:
	bra.w	L_008E1A
L_008ED2:
	cmpi.b	#0xc,0x17(a3,d3.w)
	bne.w	L_008E1A
	tst.w	0x1c(a3,d3.w)
	bne.w	L_008E1A
	move.w	#0x80,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x18(a7),d0
	bhi.s	L_008F14
	sub.w	d2,d1
	cmp.w	0x1a(a7),d1
	bhi.s	L_008F14
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x18(a7),d0
	bcs.s	L_008F14
	add.w	d2,d1
	cmp.w	0x1a(a7),d1
	bcs.s	L_008F14
	bra.w	find_at_found
L_008F14:
	bra.w	L_008E1A
L_008F18:
	moveq	#0x0,d0
	move.b	0x17(a3,d3.w),d0
	add.b	d0,d0
	move.w	find_at_statics(pc,d0.w),d0
	jmp	find_at_statics(pc,d0.w)
; find_at_statics (008F28): By static type: 1 within 0x80, 0xC within 0xC0, the rest none.
find_at_statics:
	.word	L_008F7E-find_at_statics
	.word	L_008F82-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008FB2-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
	.word	L_008F7E-find_at_statics
L_008F7E:
	bra.w	L_008E1A
L_008F82:
	move.w	#0x80,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x18(a7),d0
	bhi.s	L_008F7E
	sub.w	d2,d1
	cmp.w	0x1a(a7),d1
	bhi.s	L_008F7E
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x18(a7),d0
	bcs.s	L_008F7E
	add.w	d2,d1
	cmp.w	0x1a(a7),d1
	bcs.s	L_008F7E
	bra.w	find_at_found
L_008FB2:
	move.w	#0xc0,d2
	movem.w	0x4(a3,d3.w),d0-d1
	sub.w	d2,d0
	cmp.w	0x18(a7),d0
	bhi.s	L_008F7E
	sub.w	d2,d1
	cmp.w	0x1a(a7),d1
	bhi.s	L_008F7E
	add.w	d2,d2
	add.w	d2,d0
	cmp.w	0x18(a7),d0
	bcs.s	L_008F7E
	add.w	d2,d1
	cmp.w	0x1a(a7),d1
	bcs.s	L_008F7E
	bra.w	find_at_found
; _FindAgentAhead (008FE2): C: FindAgentAhead(obj, dist): the person (not obj, not hidden or dead) of
; the same group (same leader, or leading or led by obj) within dist of the point obj reaches by moving
; at twice its speed; 0 if none. _cursor is restored to obj's position.
_FindAgentAhead:
	movem.l	d3/a2-a3,-(a7)
	movea.l	0x10(a7),a0
	moveq	#0x0,d0
	move.b	0x18(a0),d0
	move.w	d0,-(a7)
	move.b	0x50(a0),d0
	add.w	d0,d0
	move.w	d0,-(a7)
	bsr.w	_MoveCursorFast
	addq.w	#0x4,a7
	tst.w	d0
	bpl.s	L_00906E
	lea	_cursor.w,a0
	moveq	#0x5e,d2
	move.w	0x14(a7),d3
	asr.w	#0x1,d3
	sub.w	d3,(a0)
	moveq	#0x0,d0
	move.b	(a0)+,d0
	subq.b	#0x1,d0
	cmp.b	d2,d0
	bhi.s	L_00906C
	addq.w	#0x1,a0
	sub.w	d3,(a0)
	moveq	#0x0,d1
	move.b	(a0),d1
	subq.b	#0x1,d1
	cmp.b	d2,d1
	bhi.s	L_00906C
	sub.w	d3,(a0)
	sub.w	d3,-(a0)
	add.w	d3,d3
	add.w	d3,d3
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a3
	movea.l	0x10(a7),a2
	move.w	(a1)+,d2
	beq.s	L_009056
	bsr.s	agent_ahead_list
L_009056:
	move.w	(a1)+,d2
	beq.s	L_00905C
	bsr.s	agent_ahead_list
L_00905C:
	adda.w	#0xbc,a1
	move.w	(a1)+,d2
	beq.s	L_009066
	bsr.s	agent_ahead_list
L_009066:
	move.w	(a1)+,d2
	beq.s	L_00906C
	bsr.s	agent_ahead_list
L_00906C:
	suba.l	a0,a0
L_00906E:
	movea.l	0x10(a7),a1
	move.l	0x4(a1),_cursor.w
	movem.l	(a7)+,d3/a2-a3
L_00907C:
	rts
L_00907E:
	move.w	0(a3,d2.w),d2
	beq.s	L_00907C
; agent_ahead_list (009084): FindAgentAhead for the object list starting at d2.
agent_ahead_list:
	lea	0(a3,d2.w),a0
	cmpi.b	#0x1,0x16(a0)
	bne.s	L_00907E
	cmpa.l	a0,a2
	beq.s	L_00907E
	moveq	#-112,d0
	and.b	0x9(a0),d0
	bne.s	L_00907E
	movem.w	0x4(a0),d0-d1
	sub.w	_cursor_x.w,d0
	cmp.w	d3,d0
	bcc.s	L_00907E
	sub.w	_cursor_y.w,d1
	cmp.w	d3,d1
	bcc.s	L_00907E
	move.w	0x20(a0),d0
	move.w	0x20(a2),d1
	cmp.w	d0,d1
	beq.s	L_0090CA
	add.w	a3,d0
	cmp.w	a2,d0
	beq.s	L_0090CA
	add.w	a3,d1
	cmp.w	a0,d1
	bne.s	L_00907E
L_0090CA:
	addq.w	#0x4,a7
	bra.s	L_00906E
L_0090CE:
	moveq	#0x0,d0
	rts
; _VehicleNearPos (0090D2): C: VehicleNearPos(x, y): 1 if a vehicle (not a wreck, not a train) is in the
; 5x5 tiles around (x, y), else 0.
_VehicleNearPos:
	lea	0x4(a7),a0
	moveq	#0x5b,d2
	moveq	#0x0,d0
	move.b	(a0)+,d0
	subq.b	#0x2,d0
	cmp.b	d2,d0
	bhi.s	L_0090CE
	addq.w	#0x1,a0
	moveq	#0x0,d1
	move.b	(a0),d1
	subq.b	#0x2,d1
	cmp.b	d2,d1
	bhi.s	L_0090CE
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a0
	bra.s	L_00912C
L_00910A:
	move.w	0(a0,d2.w),d2
	beq.s	L_00912A
; vehicle_near_list (009110): VehicleNearPos for the object list starting at d2.
vehicle_near_list:
	cmpi.b	#0x2,0x16(a0,d2.w)
	bne.s	L_00910A
	btst.b	#0x4,0x9(a0,d2.w)
	bne.s	L_00910A
	tst.w	0x26(a0,d2.w)
	bne.s	L_00910A
	addq.w	#0x4,a7
	moveq	#0x1,d0
L_00912A:
	rts
L_00912C:
	move.w	(a1)+,d2
	beq.s	L_009132
	bsr.s	vehicle_near_list
L_009132:
	move.w	(a1)+,d2
	beq.s	L_009138
	bsr.s	vehicle_near_list
L_009138:
	move.w	(a1)+,d2
	beq.s	L_00913E
	bsr.s	vehicle_near_list
L_00913E:
	move.w	(a1)+,d2
	beq.s	L_009144
	bsr.s	vehicle_near_list
L_009144:
	move.w	(a1)+,d2
	beq.s	L_00914A
	bsr.s	vehicle_near_list
L_00914A:
	adda.w	#0xb6,a1
	move.w	(a1)+,d2
	beq.s	L_009154
	bsr.s	vehicle_near_list
L_009154:
	move.w	(a1)+,d2
	beq.s	L_00915A
	bsr.s	vehicle_near_list
L_00915A:
	move.w	(a1)+,d2
	beq.s	L_009160
	bsr.s	vehicle_near_list
L_009160:
	move.w	(a1)+,d2
	beq.s	L_009166
	bsr.s	vehicle_near_list
L_009166:
	move.w	(a1)+,d2
	beq.s	L_00916C
	bsr.s	vehicle_near_list
L_00916C:
	adda.w	#0xb6,a1
	move.w	(a1)+,d2
	beq.s	L_009176
	bsr.s	vehicle_near_list2
L_009176:
	move.w	(a1)+,d2
	beq.s	L_00917C
	bsr.s	vehicle_near_list2
L_00917C:
	move.w	(a1)+,d2
	beq.s	L_009182
	bsr.s	vehicle_near_list2
L_009182:
	move.w	(a1)+,d2
	beq.s	L_009188
	bsr.s	vehicle_near_list2
L_009188:
	move.w	(a1)+,d2
	beq.s	L_00918E
	bsr.s	vehicle_near_list2
L_00918E:
	adda.w	#0xb6,a1
	move.w	(a1)+,d2
	beq.s	L_009198
	bsr.s	vehicle_near_list2
L_009198:
	move.w	(a1)+,d2
	beq.s	L_00919E
	bsr.s	vehicle_near_list2
L_00919E:
	move.w	(a1)+,d2
	beq.s	L_0091A4
	bsr.s	vehicle_near_list2
L_0091A4:
	move.w	(a1)+,d2
	beq.s	L_0091AA
	bsr.s	vehicle_near_list2
L_0091AA:
	move.w	(a1)+,d2
	beq.s	L_0091B0
	bsr.s	vehicle_near_list2
L_0091B0:
	adda.w	#0xb6,a1
	move.w	(a1)+,d2
	beq.s	L_0091BA
	bsr.s	vehicle_near_list2
L_0091BA:
	move.w	(a1)+,d2
	beq.s	L_0091C0
	bsr.s	vehicle_near_list2
L_0091C0:
	move.w	(a1)+,d2
	beq.s	L_0091C6
	bsr.s	vehicle_near_list2
L_0091C6:
	move.w	(a1)+,d2
	beq.s	L_0091CC
	bsr.s	vehicle_near_list2
L_0091CC:
	move.w	(a1)+,d2
	beq.s	L_0091D2
	bsr.s	vehicle_near_list2
L_0091D2:
	moveq	#0x0,d0
	rts
L_0091D6:
	move.w	0(a0,d2.w),d2
	beq.s	L_0091F6
; vehicle_near_list2 (0091DC): The same as vehicle_near_list (used for the last 3 rows).
vehicle_near_list2:
	cmpi.b	#0x2,0x16(a0,d2.w)
	bne.s	L_0091D6
	btst.b	#0x4,0x9(a0,d2.w)
	bne.s	L_0091D6
	tst.w	0x26(a0,d2.w)
	bne.s	L_0091D6
	addq.w	#0x4,a7
	moveq	#0x1,d0
L_0091F6:
	rts
; _PersonNear (0091F8): C: PersonNear(obj): 1 if a person (not dead) is in the 3x3 tiles around obj,
; else 0 (obj itself counts).
_PersonNear:
	movea.l	0x4(a7),a0
	addq.w	#0x4,a0
	moveq	#0x5d,d2
	moveq	#0x0,d0
	move.b	(a0)+,d0
	subq.b	#0x1,d0
	bcc.s	L_00920A
	moveq	#0x0,d0
L_00920A:
	cmp.b	d2,d0
	bls.s	L_009210
	move.w	d2,d0
L_009210:
	addq.w	#0x1,a0
	moveq	#0x0,d1
	move.b	(a0),d1
	subq.b	#0x1,d1
	bcc.s	L_00921C
	moveq	#0x0,d1
L_00921C:
	cmp.b	d2,d1
	bls.s	L_009222
	move.w	d2,d1
L_009222:
	move.w	d1,d2
	add.w	d1,d1
	add.w	d2,d1
	lsl.w	#0x5,d1
	add.w	d0,d1
	add.w	d1,d1
	lea	_grid.l,a1
	adda.w	d1,a1
	lea	_objects.l,a0
	bra.s	L_00925A
L_00923E:
	move.w	0(a0,d2.w),d2
	beq.s	L_009258
; person_near_list (009244): PersonNear for the object list starting at d2.
person_near_list:
	cmpi.b	#0x1,0x16(a0,d2.w)
	bne.s	L_00923E
	btst.b	#0x4,0x9(a0,d2.w)
	bne.s	L_00923E
	addq.w	#0x4,a7
	moveq	#0x1,d0
L_009258:
	rts
L_00925A:
	move.w	(a1)+,d2
	beq.s	L_009260
	bsr.s	person_near_list
L_009260:
	move.w	(a1)+,d2
	beq.s	L_009266
	bsr.s	person_near_list
L_009266:
	move.w	(a1)+,d2
	beq.s	L_00926C
	bsr.s	person_near_list
L_00926C:
	adda.w	#0xba,a1
	move.w	(a1)+,d2
	beq.s	L_009276
	bsr.s	person_near_list
L_009276:
	move.w	(a1)+,d2
	beq.s	L_00927C
	bsr.s	person_near_list
L_00927C:
	move.w	(a1)+,d2
	beq.s	L_009282
	bsr.s	person_near_list
L_009282:
	adda.w	#0xba,a1
	move.w	(a1)+,d2
	beq.s	L_00928C
	bsr.s	person_near_list2
L_00928C:
	move.w	(a1)+,d2
	beq.s	L_009292
	bsr.s	person_near_list2
L_009292:
	move.w	(a1)+,d2
	beq.s	L_009298
	bsr.s	person_near_list2
L_009298:
	moveq	#0x0,d0
	rts
L_00929C:
	move.w	0(a0,d2.w),d2
	beq.s	L_0092B6
; person_near_list2 (0092A2): The same as person_near_list (used for the last row).
person_near_list2:
	cmpi.b	#0x1,0x16(a0,d2.w)
	bne.s	L_00929C
	btst.b	#0x4,0x9(a0,d2.w)
	bne.s	L_00929C
	addq.w	#0x4,a7
	moveq	#0x1,d0
L_0092B6:
	rts
