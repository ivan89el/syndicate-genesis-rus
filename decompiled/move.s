	.include	"hw.inc"
	.text
	.globl	_StepCursorToward
	.globl	_MoveCursorToward
	.globl	_MoveCursorFast
	.globl	_MoveCursor
	.globl	_OffMap
	.globl	_CursorOffMap
	.globl	_MoveObject
	.globl	_CanStandAt
; _StepCursorToward (005280): C: StepCursorToward(speed, dx, dy): move _cursor by speed towards (dx,
; dy), or by (dx, dy) when that is nearer (returns -1); returns the direction. No map limits (unused).
_StepCursorToward:
	movem.w	0x4(a7),d0-d2
	mulu.w	d0,d0
	muls.w	d1,d1
	muls.w	d2,d2
	add.l	d2,d1
	cmp.l	d1,d0
	bhi.s	L_0052E4
	move.l	0x6(a7),-(a7)
	bsr.w	_Angle
	addq.w	#0x4,a7
	movea.w	d0,a1
	move.w	d0,d2
	add.w	d2,d2
	lea	L_00575C(pc),a0
	adda.w	d2,a0
	move.w	0x4(a7),d0
	move.w	(a0),d1
	bmi.s	L_0052BA
	mulu.w	d0,d1
	asr.l	#0x8,d1
	add.w	d1,_cursor_x.w
	bra.s	L_0052C4
L_0052BA:
	neg.w	d1
	mulu.w	d0,d1
	asr.l	#0x8,d1
	sub.w	d1,_cursor_x.w
L_0052C4:
	move.w	0x220(a0),d1
	bpl.s	L_0052D8
	neg.w	d1
	mulu.w	d0,d1
	asr.l	#0x8,d1
	sub.w	d1,_cursor_y.w
	move.w	a1,d0
	rts
L_0052D8:
	mulu.w	d0,d1
	asr.l	#0x8,d1
	add.w	d1,_cursor_y.w
	move.w	a1,d0
	rts
L_0052E4:
	movem.w	0x6(a7),d0-d1
	add.w	d0,_cursor_x.w
	add.w	d1,_cursor_y.w
	moveq	#-1,d0
	rts
; _MoveCursorToward (0052F6): C: MoveCursorToward(speed, dx, dy): as StepCursorToward, but a step off
; the map is refused and returns the direction turned 90 degrees (to slide along the edge).
_MoveCursorToward:
	movem.w	0x4(a7),d0-d2
	mulu.w	d0,d0
	muls.w	d1,d1
	muls.w	d2,d2
	add.l	d2,d1
	cmp.l	d1,d0
	bhi.s	L_00536E
	move.l	0x6(a7),-(a7)
	bsr.w	_Angle
	addq.w	#0x4,a7
	movea.w	d0,a1
	move.w	d0,d2
	add.w	d2,d2
	lea	L_00575C(pc),a0
	adda.w	d2,a0
	move.w	0x4(a7),d2
	move.w	(a0),d1
	bmi.s	L_00532C
	mulu.w	d2,d1
	asr.l	#0x8,d1
	bra.s	L_005334
L_00532C:
	neg.w	d1
	mulu.w	d2,d1
	asr.l	#0x8,d1
	neg.w	d1
L_005334:
	add.w	_cursor_x.w,d1
	move.w	0x220(a0),d0
	bmi.s	L_005344
	mulu.w	d0,d2
	asr.l	#0x8,d2
	bra.s	L_00534C
L_005344:
	neg.w	d0
	mulu.w	d0,d2
	asr.l	#0x8,d2
	neg.w	d2
L_00534C:
	add.w	_cursor_y.w,d2
	moveq	#-112,d0
	add.w	d1,d0
	cmpi.w	#0x5f20,d0
	bcc.s	L_005380
	moveq	#-112,d0
	add.w	d2,d0
	cmpi.w	#0x5f20,d0
	bcc.s	L_005380
	movem.w	d1-d2,_cursor.w
	move.w	a1,d0
	rts
L_00536E:
	movem.w	0x6(a7),d0-d1
	add.w	d0,_cursor_x.w
	add.w	d1,_cursor_y.w
	moveq	#-1,d0
	rts
L_005380:
	blt.s	L_00538C
	move.w	a1,d0
	btst	#0x5,d0
	bne.s	L_00539A
	bra.s	L_005394
L_00538C:
	move.w	a1,d0
	btst	#0x5,d0
	beq.s	L_00539A
L_005394:
	subi.b	#0x40,d0
	rts
L_00539A:
	addi.b	#0x40,d0
	rts
; _MoveCursorFast (0053A0): C: MoveCursorFast(speed, dir): MoveCursor at double speed when _double_move.
_MoveCursorFast:
	movem.w	0x4(a7),d0-d1
	tst.b	_double_move.l
	beq.s	L_0053B8
	add.w	d0,d0
	bra.s	L_0053B8
; _MoveCursor (0053B2): C: MoveCursor(speed, dir): move _cursor by speed in direction dir (0-255) within
; the map; returns -1, or dir turned 90 degrees if the step would leave the map.
_MoveCursor:
	movem.w	0x4(a7),d0-d1
L_0053B8:
	add.w	d1,d1
	lea	L_00575C(pc),a0
	adda.w	d1,a0
	move.w	0x220(a0),d1
	bmi.s	L_0053CC
	mulu.w	d0,d1
	asr.l	#0x8,d1
	bra.s	L_0053D4
L_0053CC:
	neg.w	d1
	mulu.w	d0,d1
	asr.l	#0x8,d1
	neg.w	d1
L_0053D4:
	add.w	_cursor_y.w,d1
	move.w	(a0),d2
	bmi.s	L_0053E2
	mulu.w	d2,d0
	asr.l	#0x8,d0
	bra.s	L_0053EA
L_0053E2:
	neg.w	d2
	mulu.w	d2,d0
	asr.l	#0x8,d0
	neg.w	d0
L_0053EA:
	add.w	_cursor_x.w,d0
	moveq	#-112,d2
	add.w	d0,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_00540C
	moveq	#-112,d2
	add.w	d1,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_00540C
	movem.w	d0-d1,_cursor.w
	moveq	#-1,d0
	rts
L_00540C:
	move.w	0x6(a7),d0
	btst	#0x5,d0
	beq.s	L_00541C
	subi.b	#0x40,d0
	rts
L_00541C:
	addi.b	#0x40,d0
	rts
; _OffMap (005422): C: OffMap(x, y): -1 if (x, y) is outside the playable map (0x70-0x5F8F), else 0
; (unused).
_OffMap:
	movem.w	0x4(a7),d0-d1
	moveq	#-112,d2
	add.w	d0,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_005440
	moveq	#-112,d2
	add.w	d1,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_005440
	moveq	#0x0,d0
	rts
L_005440:
	moveq	#-1,d0
	rts
; _CursorOffMap (005444): C: CursorOffMap(): OffMap(_cursor).
_CursorOffMap:
	movem.w	_cursor.w,d0-d1
	moveq	#-112,d2
	add.w	d0,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_005462
	moveq	#-112,d2
	add.w	d1,d2
	cmpi.w	#0x5f20,d2
	bcc.s	L_005462
	moveq	#0x0,d0
	rts
L_005462:
	moveq	#-1,d0
	rts
; _MoveObject (005466): C: MoveObject(obj, x, y): clamp to 0-0x5FFF and store obj x, y; when the tile
; (high bytes) changes, move obj from its old tile's list in _grid (96x96 heads; obj +0 next, +2 prev,
; flags +9 bit 2 = listed) to the head of the new one.
_MoveObject:
	movea.l	0x4(a7),a0
	movem.w	0x8(a7),d1-d2
	move.w	#0x5fff,d0
	cmp.w	d1,d0
	bcc.s	L_005484
	blt.s	L_00547E
	moveq	#0x0,d1
	bra.s	L_005480
L_00547E:
	move.w	d0,d1
L_005480:
	move.w	d1,0x8(a7)
L_005484:
	cmp.w	d2,d0
	bcc.s	L_005494
	blt.s	L_00548E
	moveq	#0x0,d2
	bra.s	L_005490
L_00548E:
	move.w	d0,d2
L_005490:
	move.w	d2,0xa(a7)
L_005494:
	moveq	#0x0,d0
	move.b	0xa(a7),d0
	move.w	d0,d2
	add.w	d2,d2
	add.w	d0,d2
	lsl.w	#0x5,d2
	move.b	0x8(a7),d0
	add.w	d0,d2
	move.b	0x6(a0),d0
	move.w	d0,d1
	add.w	d1,d1
	add.w	d0,d1
	lsl.w	#0x5,d1
	move.b	0x4(a0),d0
	add.w	d0,d1
	cmp.w	d1,d2
	beq.s	L_005512
	move.l	a2,-(a7)
	add.w	d1,d1
	add.w	d2,d2
	lea	_grid.l,a1
	lea	_objects.l,a2
	btst.b	#0x2,0x9(a0)
	beq.s	L_0054F2
	move.w	0x2(a0),d0
	beq.s	L_0054E4
	move.w	(a0),0(a2,d0.w)
	bra.s	L_0054E8
L_0054E4:
	move.w	(a0),0(a1,d1.w)
L_0054E8:
	move.w	(a0),d0
	beq.s	L_0054F2
	move.w	0x2(a0),0x2(a2,d0.w)
L_0054F2:
	move.w	a0,d0
	sub.w	a2,d0
	clr.w	0x2(a0)
	move.w	0(a1,d2.w),(a0)
	beq.s	L_005506
	move.w	(a0),d1
	move.w	d0,0x2(a2,d1.w)
L_005506:
	move.w	d0,0(a1,d2.w)
	bset.b	#0x2,0x9(a0)
	movea.l	(a7)+,a2
L_005512:
	move.l	0x8(a7),0x4(a0)
	rts
	.byte	0x4e,0x75
; _CanStandAt (00551C): C: CanStandAt(x, y): 0 off the map or on a tile holding an object of type 0x26;
; else by the tile's shape in _tile_map: 1 = walkable, half and diagonal shapes test the position inside
; the tile (low bytes).
_CanStandAt:
	lea	0x4(a7),a0
	moveq	#-112,d0
	add.w	(a0)+,d0
	cmpi.w	#0x5f20,d0
	bcc.s	L_005588
	moveq	#-112,d0
	add.w	(a0),d0
	cmpi.w	#0x5f20,d0
	bcc.s	L_005588
	moveq	#0x0,d0
	lea	_grid.l,a1
	move.b	0x6(a7),d0
	move.w	d0,d1
	add.w	d1,d1
	add.w	d0,d1
	lsl.w	#0x5,d1
	move.b	0x4(a7),d0
	add.w	d0,d1
	add.w	d1,d1
	move.w	0(a1,d1.w),d0
	beq.s	L_00556A
	lea	_objects.l,a1
	moveq	#0x26,d1
L_00555E:
	cmp.b	0x17(a1,d0.w),d1
	beq.s	L_005588
	move.w	0(a1,d0.w),d0
	bne.s	L_00555E
L_00556A:
	move.b	(a0),d0
	movea.l	_tile_map.w,a0
	add.w	d0,d0
	adda.w	0(a0,d0.w),a0
	move.b	0x4(a7),d0
	move.b	0(a0,d0.w),d0
	add.w	d0,d0
	jmp	L_00558C(pc,d0.w)
L_005584:
	moveq	#0x1,d0
	rts
L_005588:
	moveq	#0x0,d0
	rts
L_00558C:
	bra.s	L_005584
	bra.s	L_0055E0
	bra.s	L_005588
	bra.s	L_0055EE
	bra.s	L_0055FE
	bra.s	L_00560E
	bra.s	L_0055E0
	bra.s	L_005588
	bra.s	L_0055EE
	bra.s	L_0055FE
	bra.s	L_00560E
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_0055E0
	bra.s	L_005588
	bra.s	L_0055EE
	bra.s	L_0055FE
	bra.s	L_00560E
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_00561C
	bra.s	L_005638
	bra.s	L_005644
	bra.s	L_005584
	bra.s	L_0055E0
	bra.s	L_0055EE
	bra.s	L_0055FE
	bra.s	L_00560E
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_005584
	bra.s	L_0055E0
	bra.s	L_0055EE
	bra.s	L_0055FE
	bra.s	L_00560E
L_0055E0:
	move.b	0x7(a7),d0
	cmp.b	0x5(a7),d0
	bcc.s	L_005650
	moveq	#0x0,d0
	rts
L_0055EE:
	move.b	0x7(a7),d0
	not.b	d0
	cmp.b	0x5(a7),d0
	bls.s	L_005650
	moveq	#0x0,d0
	rts
L_0055FE:
	move.b	0x7(a7),d0
	not.b	d0
	cmp.b	0x5(a7),d0
	bcc.s	L_005650
	moveq	#0x0,d0
	rts
L_00560E:
	move.b	0x7(a7),d0
	cmp.b	0x5(a7),d0
	bls.s	L_005650
	moveq	#0x0,d0
	rts
L_00561C:
	moveq	#-80,d0
	add.b	0x5(a7),d0
	cmpi.b	#0xa0,d0
	bcc.s	L_005650
L_005628:
	moveq	#-48,d0
	add.b	0x7(a7),d0
	cmpi.b	#0xc0,d0
	bcc.s	L_005650
	moveq	#0x0,d0
	rts
L_005638:
	cmpi.b	#0x90,0x5(a7)
	bhi.s	L_005628
	moveq	#0x1,d0
	rts
L_005644:
	cmpi.b	#0x70,0x5(a7)
	bcs.s	L_005628
	moveq	#0x1,d0
	rts
L_005650:
	moveq	#0x1,d0
	rts
	.byte	0x70,0x00,0x4e,0x75
