	.include	"hw.inc"
	.text
	.globl	draw_kind_m1
	.globl	draw_kind_table
	.globl	draw_kind_person
	.globl	draw_kind_vehicle
	.globl	draw_kind_effect
	.globl	draw_kind_item
	.globl	draw_kind_static
	.globl	draw_objects_end
	.globl	agent_draw_recs
	.globl	agent_draw_recs2
	.globl	agent_draw_links
	.globl	item_sprite_kind
	.globl	draw_static
	.globl	static_draw_table
	.globl	draw_bobbing
	.globl	_DrawTargetMarkers
	.globl	draw_target_marker
	.globl	_Square
	.globl	_Sqrt
	.globl	isqrt
	.globl	_MemClear
	.globl	_MemCopy
	.globl	_Angle
	.globl	strlen_a0
	.globl	fill_longs
	.globl	unpack_tiles_at
	.globl	unpack_tiles
	.globl	unpack_tiles_map_rel
	.globl	unpack_tiles_map
	.globl	add_to_cells
; draw_kind_m1 (005EBC): Entry -1 of draw_kind_table: back to the row loop of _DrawObjects (unused).
draw_kind_m1:
	bra.w	draw_objects_row
; draw_kind_table (005EC0): _DrawObjects dispatch by obj kind (4 bytes each): 0 nothing, 1 person, 2
; vehicle, 3 effect, 4 item, 5 static.
draw_kind_table:
	rts
	.byte	0x4e,0x75
; draw_kind_person (005EC4): Table entry: draw_person.
draw_kind_person:
	bra.w	draw_person
; draw_kind_vehicle (005EC8): Table entry: draw_vehicle.
draw_kind_vehicle:
	bra.w	draw_vehicle
; draw_kind_effect (005ECC): Table entry: draw_effect.
draw_kind_effect:
	bra.w	draw_effect
; draw_kind_item (005ED0): Table entry: draw_item.
draw_kind_item:
	bra.w	draw_item
; draw_kind_static (005ED4): Table entry: draw_static.
draw_kind_static:
	bra.w	draw_static
; draw_objects_end (005ED8): End of _DrawObjects: terminate _onscreen_list, store its length, end the 4
; agent sprite-link lists.
draw_objects_end:
	adda.w	#0xa,a7
	clr.w	(a4)
	suba.w	#0xf6c2,a4
	move.w	a4,_onscreen_room.w
	moveq	#0x3,d1
	lea	_agent_draw+0xe.w,a0
	adda.w	_draw_buf_ofs.w,a0
	moveq	#0x1c,d0
L_005EF2:
	movea.w	(a0),a1
	st.b	(a1)
	adda.w	d0,a0
	dbra	d1,L_005EF2
	movem.l	(a7)+,d3-d7/a2-a6
	rts
	.byte	0x00,0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,0x00,0x00
	.byte	0x00,0x02,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,0x00,0x00
; draw_person (005F22): Draw person a3 at screen d0, d1 (a5 = map tile shape). Player agents (faction 8)
; go to draw_agent. Others: sprite priority from the plane cells under the feet; enemies that are alive,
; on foot and within range join _onscreen_list (bit per faction in _onscreen_mask); then by faction / 4
; through person_draw_table.
draw_person:
	cmpi.b	#0x8,0x19(a3)
	beq.w	draw_agent
	subq.w	#0x8,d0
	addq.w	#0x2,d1
	move.w	d0,d3
	move.w	d1,d4
	addq.w	#0x4,d3
	bsr.w	plane_cell_at
	or.w	(a0),d2
	not.w	d2
	andi.w	#0x8000,d2
	moveq	#-4,d3
	and.b	0x19(a3),d3
	ext.w	d3
	cmpi.w	#0x24,d3
	bcc.s	person_draw_table
	.word	0x383b,0x30ac	; move.w $5efe(pc, d3.w), d4
	beq.s	L_005FAA
	tst.w	0x12(a3)
	bmi.s	L_005FAA
	move.w	0x24(a3),d5
	beq.s	L_005F82
	lea	_objects.l,a1
	cmpi.b	#0x2,0x16(a1,d5.w)
	beq.s	L_005F7C
L_005F70:
	move.w	0x24(a1,d5.w),d5
	cmpi.b	#0x2,0x16(a1,d5.w)
	bne.s	L_005F70
L_005F7C:
	tst.w	0x26(a1,d5.w)
	bne.s	L_005FAA
L_005F82:
	tst.w	0x20(a3)
	beq.s	L_005F90
	cmpi.w	#0x162,0x20(a3)
	bcs.s	L_005FAA
L_005F90:
	cmpi.w	#0x130,d0
	bhi.s	L_005FAA
	addq.w	#0x4,_onscreen_room.w
	bgt.s	L_005FAA
	cmpa.w	#0xf6fe,a4
	bcc.s	L_005FAA
	or.b	d4,_onscreen_mask.w
	move.w	d4,(a4)+
	move.w	d6,(a4)+
L_005FAA:
	jmp	person_draw_table(pc,d3.w)
; person_draw_table (005FAE): draw_person dispatch by faction / 4: 0 none, 4 enemy agent, 8 none (player
; agents), 0xC-0x13 enforcer, 0x14-0x1B guard, 0x1C civilian (palette line 1), 0x20 civilian.
person_draw_table:
	rts
	.byte	0x4e,0x75
	bra.w	draw_enemy_agent
	rts
	.byte	0x4e,0x75
	bra.w	draw_enforcer
	bra.w	draw_enforcer
	bra.w	draw_guard
	bra.w	draw_guard
	bra.w	draw_civilian_alt
	bra.w	draw_civilian
; draw_enforcer (005FD2): Unless under a roof (shape >= 0x1D), hidden (flags bit 7) or dead (bit 4):
; lower piece 0x6AC, upper piece 0x6B4 (tile 0x48E) that bobs with _clock while standing (speed 0), and
; an extra piece 0x6B0 cycling 4 frames when shown_frame is 0xEC.
draw_enforcer:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_006040
	ori.w	#0x48e,d2
	tst.b	0x9(a3)
	bpl.s	L_005FF6
	rts
; draw_guard (005FE4): draw_enforcer with upper tile 0x4494.
draw_guard:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_006040
	ori.w	#0x4494,d2
	tst.b	0x9(a3)
	bpl.s	L_005FF6
	rts
L_005FF6:
	btst.b	#0x4,0x9(a3)
	bne.s	L_006040
	move.w	d2,d3
	andi.w	#0x8000,d2
	ori.w	#0x48c,d2
	lea	0x6ac.w,a0
	subq.w	#0x8,d1
	bsr.w	queue_sprite_lim
	move.w	d3,d2
	tst.b	0x50(a3)
	bne.s	L_00602C
	moveq	#0x70,d3
	and.w	_clock+2.w,d3
	lsr.w	#0x4,d3
	bclr	#0x2,d3
	beq.s	L_00602A
	neg.w	d3
L_00602A:
	add.w	d3,d1
L_00602C:
	subi.w	#0x10,d1
	lea	0x6b4.w,a0
	bsr.w	queue_sprite_hw_lim
	cmpi.w	#0xec,0x10(a3)
	beq.s	L_006042
L_006040:
	rts
L_006042:
	moveq	#0x3,d3
	and.b	_game_frame.w,d3
	add.w	d3,d3
	andi.w	#0x8000,d2
	add.w	L_00605A(pc,d3.w),d2
	lea	0x6b0.w,a0
	bra.w	queue_sprite_hw_lim
L_00605A:
	.byte	0x05,0x81,0x05,0x85,0x05,0x89,0x05,0x85,0x00,0x01,0xff,0x01,0xff,0xff,0x01,0xff
	.byte	0x01,0xff,0xff
L_00606D:
	.byte	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	.byte	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
; agent_slot_ofs (00608C): agent_draw_recs offset by agent number (from the object address: bits 3-4 of its offset in _agents).
agent_slot_ofs:
	.byte	0x00,0x06,0x04,0x02
; agent_draw_recs (00608E): Low words of the 4 _agent_draw records (0x1C apart).
agent_draw_recs:
	.word	0xcdd6,0xcdf2,0xce0e,0xce2a
; draw_agent (006098): Draw player agent a3: its _agent_draw record (by its slot) gets its screen
; position; under a roof (shape >= 0x1D, or hidden and hp < 0) only a position marker (piece 0x69C);
; else the body pieces of its anim (anim table ROM 0x30B3A, frame sets ROM 0x2AC1C and 0x2B0C8) with
; priority by the plane cells, the held weapon pieces, and an extra piece above when the head is
; covered. Each sprite's list index is kept in the record for the sprite link fix-up.
draw_agent:
	move.w	a3,d5
	subi.w	#0x5394,d5
	lsr.w	#0x3,d5
	andi.w	#0x3,d5
	move.b	agent_slot_ofs(pc,d5.w),d5
	.word	0x347b,0x50e6	; movea.w $6090(pc, d5.w), a2
	adda.w	_draw_buf_ofs.w,a2
	movem.w	0x2(a2),d3-d4
	asr.w	#0x4,d3
	asr.w	#0x5,d4
	sub.w	_view_org_x.w,d3
	sub.w	_view_org_y.w,d4
	exg.l	d0,d3
	exg.l	d1,d4
	sub.w	d0,d3
	sub.w	d1,d4
	movem.w	d3-d4,0x6(a2)
	movem.w	d3-d4,0xa(a2)
	subq.w	#0x8,d0
	addq.w	#0x2,d1
	moveq	#-11,d3
	add.b	(a5),d3
	bcs.s	L_0060F8
	move.b	L_00606D(pc,d3.w),d3
	beq.s	L_0060F8
	bmi.s	L_0060F4
	move.w	d0,d3
	addq.w	#0x8,d3
	move.w	d1,d4
	bsr.w	plane_cell_at
	bra.s	L_006116
L_0060F4:
	moveq	#0x0,d2
	bra.s	L_00611C
L_0060F8:
	move.w	d0,d3
	move.w	_scroll_step.w,d4
	bpl.s	L_006102
	add.w	d4,d3
L_006102:
	move.w	d1,d4
	addq.w	#0x2,d4
	bsr.w	plane_cell_at
	or.w	(a0),d2
	or.w	(a0),d2
	tst.w	_scroll_step.w
	beq.s	L_006116
	or.w	(a0),d2
L_006116:
	not.w	d2
	andi.w	#0x8000,d2
L_00611C:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_00612E
	tst.b	0x9(a3)
	bpl.s	L_006156
	tst.w	0x12(a3)
	bmi.s	L_006154
L_00612E:
	addi.w	#0x84,d0
	addi.w	#0x60,d1
	move.w	d5,d2
	lsr.w	#0x1,d2
	addi.w	#0xc488,d2
	lea	0x69c.w,a0
	st.b	(a2)
	movea.w	0xe(a2),a1
	move.w	_sprite_len.w,(a1)+
	move.w	a1,0xe(a2)
	bra.w	queue_sprite_hw_lim
L_006154:
	rts
L_006156:
	lea	0x2ac1c.l,a0
	move.w	0xe(a3),d3
	subq.w	#0x1,d3
	bls.s	L_006154
	movea.w	0xe(a2),a1
	lsl.w	#0x3,d3
	lea	0x30b3a.l,a2
	adda.w	d3,a2
	moveq	#0x0,d3
	move.b	(a2)+,d3
	beq.s	L_00617C
	move.w	d1,-(a7)
	move.w	d0,-(a7)
L_00617C:
	move.w	d3,-(a7)
	move.b	(a2)+,d3
	add.w	(a2)+,d2
	movea.l	a1,a2
	adda.w	0(a0,d3.w),a0
	move.w	_sprite_len.w,(a2)+
	move.w	(a0)+,d4
	add.w	d4,d1
	bsr.w	queue_sprite_bottom_lim
	add.w	(a0)+,d0
	bmi.w	L_006254
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	add.w	(a0)+,d2
	movea.w	d5,a0
	add.w	-0x3268(a0),d2
	lea	0x69c.w,a0
	move.w	_sprite_len.w,(a2)+
	bsr.w	queue_sprite_hw_lim
	tst.w	(a7)
	beq.s	L_0061BC
	add.w	d4,0x4(a7)
L_0061BC:
	tst.w	d2
	bmi.s	L_0061EE
	sub.w	d4,d1
	moveq	#-124,d3
	moveq	#-124,d4
	add.w	d1,d4
	ble.s	L_0061EE
	add.w	d0,d3
	move.w	d2,-(a7)
	bsr.w	plane_cell_at
	bpl.s	L_0061EC
	subq.w	#0x8,d1
	move.w	#0xc488,d2
	move.w	d5,d3
	lsr.w	#0x1,d3
	add.w	d3,d2
	lea	0x69c.w,a0
	move.w	_sprite_len.w,(a2)+
	bsr.w	queue_sprite_hw_lim
L_0061EC:
	move.w	(a7)+,d2
L_0061EE:
	move.w	(a7)+,d0
	beq.s	L_00623C
L_0061F2:
	lea	0x2b0c8.l,a0
	adda.w	0(a0,d0.w),a0
	move.w	(a7)+,d0
	move.w	(a7)+,d1
	add.w	(a0)+,d0
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	move.w	_sprite_len.w,(a2)+
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bmi.s	L_00623C
L_006214:
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	cmpi.w	#0x259f,0x2(a0)
	bne.s	L_006230
	move.b	0x4(a3),d3
	add.b	_game_frame.w,d3
	btst	#0x0,d3
	beq.s	L_00623C
L_006230:
	move.w	_sprite_len.w,(a2)+
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bpl.s	L_006214
L_00623C:
	movea.w	agent_draw_recs2(pc,d5.w),a0
	adda.w	_draw_buf_ofs.w,a0
	st.b	(a0)
	move.w	a2,0xe(a0)
	rts
; agent_draw_recs2 (00624C): The same table as agent_draw_recs.
agent_draw_recs2:
	.word	0xcdd6,0xcdf2,0xce0e,0xce2a
L_006254:
	add.w	(a0)+,d1
	andi.w	#0x6000,d2
	bsr.w	queue_sprite_hw_lim
	move.w	(a7)+,d0
	bne.s	L_0061F2
	rts
; draw_enemy_agent (006264): Body pieces of anim a3 (frame set ROM 0x2AC1C, palette line 1) unless under
; a roof or hidden.
draw_enemy_agent:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_006292
	lea	0x2ac1c.l,a0
	addi.w	#0x2000,d2
	tst.b	0x9(a3)
	bpl.s	L_006294
	rts
; draw_civilian_alt (00627C): draw_civilian with palette line 1.
draw_civilian_alt:
	addi.w	#0x2000,d2
; draw_civilian (006280): Body pieces of anim a3 (frame set ROM 0x2AE6C) unless under a roof or hidden;
; carried items (frame set ROM 0x2B0C8).
draw_civilian:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_006292
	lea	0x2ae6c.l,a0
	tst.b	0x9(a3)
	bpl.s	L_006294
L_006292:
	rts
L_006294:
	move.w	0xe(a3),d3
	subq.w	#0x1,d3
	bls.s	L_006292
	lsl.w	#0x3,d3
	lea	0x30b3a.l,a2
	adda.w	d3,a2
	moveq	#0x0,d3
	move.b	(a2)+,d3
	beq.s	L_0062B0
	move.w	d1,-(a7)
	move.w	d0,-(a7)
L_0062B0:
	move.w	d3,-(a7)
	move.b	(a2)+,d3
	add.w	(a2)+,d2
	adda.w	0(a0,d3.w),a0
	move.w	(a0)+,d4
	add.w	d4,d1
	bsr.w	queue_sprite_bottom_lim
	add.w	(a0)+,d0
	bmi.s	L_006328
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	add.w	(a0)+,d2
	btst.b	#0x0,0x39(a3)
	beq.s	L_0062D8
	addq.w	#0x6,d2
L_0062D8:
	lea	0x69c.w,a0
	bsr.w	queue_sprite_hw_lim
	move.w	(a7)+,d0
	beq.s	L_006326
L_0062E4:
	lea	0x2b0c8.l,a0
	adda.w	0(a0,d0.w),a0
	move.w	(a7)+,d0
	move.w	(a7)+,d1
	add.w	d4,d1
	add.w	(a0)+,d0
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	cmpi.b	#0x4,0x19(a3)
	bne.s	L_006310
	cmpa.l	#0x2b466,a0
	bcc.s	L_006310
	addi.w	#0x2000,d2
L_006310:
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bmi.s	L_006326
L_006318:
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bpl.s	L_006318
L_006326:
	rts
L_006328:
	add.w	(a0)+,d1
	andi.w	#0x6000,d2
	bsr.w	queue_sprite_hw_lim
	move.w	(a7)+,d0
	bne.s	L_0062E4
	rts
; draw_vehicle (006338): Draw vehicle a3 (not when +0x26 route is set: trains are drawn elsewhere): if
; its first rider is a player agent, the agent's _agent_draw record takes the vehicle's position; one
; 4-cell sprite (piece 0x6D8, frames by dir from ROM 0x2B54C) or, with flags bit 4, the wreck (piece
; 0x6D0, mirrored by dir bit 7).
draw_vehicle:
	tst.w	0x26(a3)
	beq.s	L_006340
	rts
L_006340:
	move.w	0x1a(a3),d3
	beq.s	L_00637C
	lea	_objects.l,a0
	tst.w	0x8(a0,d3.w)
	bpl.s	L_00637C
	subq.w	#0x2,d3
	lsr.w	#0x2,d3
	andi.w	#0x6,d3
	movea.w	agent_draw_links(pc,d3.w),a2
	adda.w	_draw_buf_ofs.w,a2
	movea.w	(a2),a0
	move.w	_sprite_len.w,(a0)+
	move.w	a0,(a2)
	movem.w	-0xc(a2),d0-d1
	asr.w	#0x4,d0
	asr.w	#0x5,d1
	sub.w	_view_org_x.w,d0
	sub.w	_view_org_y.w,d1
L_00637C:
	moveq	#-16,d3
	add.w	d0,d3
	move.w	d1,d4
	bsr.w	plane_cell_at
	or.w	(a0),d2
	or.w	(a0),d2
	or.w	(a0),d2
	or.w	(a0),d2
	not.w	d2
	andi.w	#0x8000,d2
	moveq	#0x0,d3
	lea	0x2b54c.l,a0
	move.b	0x19(a3),d3
	lsr.w	#0x1,d3
	add.w	0x6(a0,d3.w),d2
	btst.b	#0x4,0x9(a3)
	bne.s	L_0063D2
	move.b	0x18(a3),d3
	lsr.b	#0x6,d3
	add.b	d3,d3
	add.w	0(a0,d3.w),d2
	lea	0x6d8.w,a0
	addi.w	#0x70,d0
	addi.w	#0x65,d1
	bra.w	queue_sprite_hw_lim
; agent_draw_links (0063CA): Low words of the sprite-link pointers (+0xE) of the 4 _agent_draw records,
; by rider slot.
agent_draw_links:
	.word	0xcde4,0xce38,0xce1c,0xce00
L_0063D2:
	andi.w	#0x6000,d2
	btst.b	#0x7,0x18(a3)
	beq.s	L_0063E2
	eori.w	#0x800,d2
L_0063E2:
	addi.w	#0x78a,d2
	lea	0x6d0.w,a0
	addi.w	#0x70,d0
	addi.w	#0x7c,d1
	bra.w	queue_sprite_hw_lim
; draw_effect (0063F6): Draw effect a3: a pending sound (faction >= 0) is requested once; then by type
; through effect_draw_table: draw_effect_sprite or draw_effect_flicker.
draw_effect:
	move.b	0x19(a3),d2
	bmi.s	L_006410
	st.b	0x19(a3)
	ext.w	d2
	move.w	d0,-(a7)
	move.w	d1,-(a7)
	move.w	d2,d1
	bsr.w	queue_sound_prio
	move.w	(a7)+,d1
	move.w	(a7)+,d0
L_006410:
	cmpi.b	#0x1d,(a5)
	bcc.s	effect_draw_table
	tst.b	0x9(a3)
	bmi.s	effect_draw_table
	moveq	#0x0,d2
	move.b	0x17(a3),d2
	add.w	d2,d2
	cmpi.w	#0x6a,d2
	bcc.s	effect_draw_table
	jmp	effect_draw_table(pc,d2.w)
; effect_draw_table (00642E): draw_effect dispatch by type (2 bytes each): draw_effect_sprite,
; draw_effect_flicker or none.
effect_draw_table:
	rts
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	rts
	rts
	rts
	rts
	rts
	rts
	rts
	bra.s	draw_effect_sprite
	bra.s	draw_effect_flicker
	bra.s	draw_effect_flicker
	bra.s	draw_effect_flicker
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_sprite
	bra.s	draw_effect_flicker
	bra.s	draw_effect_flicker
	bra.s	draw_effect_flicker
	rts
	rts
	rts
; draw_effect_sprite (006498): Effect pieces of anim a3 (frame set ROM 0x2B560) with priority by the
; plane cells.
draw_effect_sprite:
	move.w	d0,d3
	move.w	d1,d4
	subq.w	#0x8,d3
	addq.w	#0x4,d4
	bsr.w	plane_cell_at
	or.w	(a0),d2
	or.w	(a0),d2
	not.w	d2
	andi.w	#0x8000,d2
	move.w	0xe(a3),d3
	subq.w	#0x1,d3
	bls.s	L_0064DC
	lsl.w	#0x3,d3
	lea	0x30b3a.l,a0
	adda.w	d3,a0
	move.w	(a0)+,d3
	add.w	(a0)+,d2
	lea	0x2b560.l,a0
	adda.w	0(a0,d3.w),a0
	add.w	(a0)+,d0
L_0064D0:
	add.w	(a0)+,d1
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bpl.s	L_0064D0
L_0064DA:
	rts
L_0064DC:
	rts
; draw_effect_flicker (0064DE): draw_effect_sprite for one piece, drawn on alternate frames by the
; effect's address when many effects are active (d7 bits 30/31).
draw_effect_flicker:
	move.l	d7,d2
	bpl.s	L_0064FA
	add.l	d2,d2
	bmi.s	L_0064F0
	move.w	a3,d2
	btst	#0x5,d2
	beq.s	L_0064FA
	rts
L_0064F0:
	move.w	a3,d2
	btst	#0x5,d2
	bne.s	L_0064FA
	rts
L_0064FA:
	move.w	d0,d3
	move.w	d1,d4
	subq.w	#0x4,d3
	addq.w	#0x4,d4
	bsr.w	plane_cell_at
	or.w	(a0),d2
	not.w	d2
	bpl.s	L_0064DA
	andi.w	#0x8000,d2
	move.w	0xe(a3),d3
	subq.w	#0x1,d3
	bls.s	L_0064DC
	lsl.w	#0x3,d3
	lea	0x30b3a.l,a0
	adda.w	d3,a0
	move.w	(a0)+,d3
	add.w	(a0)+,d2
	lea	0x2b560.l,a0
	adda.w	0(a0,d3.w),a0
	add.w	(a0)+,d0
	add.w	(a0)+,d1
	bra.w	queue_sprite_hw_lim
; draw_item (006538): Draw item a3 lying on the ground: at most 2 per frame; one cell (piece 0x69C, tile
; 0x6506 + item_sprite_kind[type - 1]), flipped by +0x21 bits 0 and 7.
draw_item:
	cmpi.b	#0x1d,(a5)
	bcc.s	L_006582
	tst.b	0x9(a3)
	bmi.s	L_006582
	cmpi.b	#0x2,_item_sprite_count.w
	bcc.s	L_006582
	addq.b	#0x1,_item_sprite_count.w
	subq.w	#0x4,d0
	subq.w	#0x4,d1
	moveq	#0x0,d2
	move.b	0x17(a3),d2
	.word	0x143b,0x2027	; move.b $6583(pc, d2.w), d2
	beq.s	L_00656C
	btst.b	#0x0,0x21(a3)
	beq.s	L_00656C
	eori.w	#0x1000,d2
L_00656C:
	tst.b	0x21(a3)
	bpl.s	L_006576
	eori.w	#0x800,d2
L_006576:
	addi.w	#0x6506,d2
	lea	0x69c.w,a0
	bra.w	queue_sprite_lim
L_006582:
	rts
; item_sprite_kind (006584): Per item type - 1: tile offset of its ground sprite.
item_sprite_kind:
	.byte	0x00,0x01,0x02,0x02,0x01,0x02,0x01,0x02,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	.byte	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	.byte	0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x01,0x00,0x00
	.byte	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
; draw_static (0065BC): Draw static object a3 by faction / 4 through static_draw_table.
draw_static:
	moveq	#-4,d3
	and.b	0x19(a3),d3
	ext.w	d3
	cmpi.w	#0x28,d3
	bcc.s	L_0065CE
	jmp	L_0065CE(pc,d3.w)
L_0065CE:
	rts
	.byte	0x4e,0x75
; static_draw_table (0065D2): draw_static dispatch: draw_door (tile 0xA527, twice), draw_door (0xAD27),
; draw_bobbing, draw_static_anim (x3, palette from _mission_tile_attr), draw_blinking (0x2D41),
; draw_blinking (0x2541).
static_draw_table:
	bra.w	draw_door
	bra.w	L_0065FC
	bra.w	L_006602
	bra.w	draw_bobbing
	bra.w	draw_static_anim
	bra.w	draw_static_anim
	bra.w	draw_static_anim
	bra.w	draw_blinking
	bra.w	L_00667E
; draw_door (0065F6): Two pieces, frame shown_frame - frame_base (door_frames); requests sample 1 on
; frame 2.
draw_door:
	move.w	#0xa527,d2
	bra.s	L_006606
L_0065FC:
	move.w	#0xa527,d2
	bra.s	L_006606
L_006602:
	move.w	#0xad27,d2
L_006606:
	move.w	0x10(a3),d3
	sub.w	0xc(a3),d3
	andi.w	#0xfffe,d3
	add.w	door_frames(pc,d3.w),d2
	bcs.s	L_006642
	addi.w	#0x78,d0
	addi.w	#0x73,d1
	lea	0x6b0.w,a0
	bsr.w	queue_sprite_hw_lim
	subq.w	#0x4,a0
	eori.w	#0x1800,d2
	subi.w	#0x10,d1
	subq.w	#0x2,d3
	bne.w	queue_sprite_hw_lim
	bsr.w	queue_sprite_hw_lim
	moveq	#0x1,d1
	bra.w	queue_sound_prio
L_006642:
	rts
; door_frames (006644): Tile offsets by door frame.
door_frames:
	.byte	0x00,0x00,0x00,0x04,0xff,0xff,0x00,0x04
; draw_bobbing (00664C): Piece 0x6AC (tile 0xA52F) moving up and down with _clock.
draw_bobbing:
	moveq	#0x30,d2
	and.w	_clock+2.w,d2
	lsr.w	#0x4,d2
	btst.b	#0x6,_clock+3.w
	beq.s	L_006660
	neg.w	d2
	addq.w	#0x4,d2
L_006660:
	sub.w	d2,d1
	move.w	#0xa52f,d2
	subq.w	#0x8,d0
	subq.w	#0x8,d1
	lea	0x6ac.w,a0
	bra.w	queue_sprite_bottom_lim
; draw_static_anim (006672): Pieces of anim a3 from the anims table (_anims, frame sets ROM 0x2B624 and
; 0x2B63C).
draw_static_anim:
	move.w	_mission_tile_attr.w,d2
	bra.s	L_0066BA
; draw_blinking (006678): Piece 0x6B0 shown on even frames, priority by the plane cells; not for type
; 0x28.
draw_blinking:
	move.w	#0x2d41,d2
	bra.s	L_006682
L_00667E:
	move.w	#0x2541,d2
L_006682:
	cmpi.b	#0x28,0x17(a3)
	beq.s	L_0066B8
	move.w	d2,-(a7)
	moveq	#-8,d3
	add.w	d0,d3
	move.w	d1,d4
	bsr.w	plane_cell_at
	or.w	(a0),d2
	or.w	(a0),d2
	not.w	d2
	andi.w	#0x8000,d2
	or.w	(a7)+,d2
	addi.w	#0x78,d0
	addi.w	#0x70,d1
	lea	0x6b0.w,a0
	btst.b	#0x0,_game_frame.w
	beq.w	queue_sprite_hw_lim
L_0066B8:
	rts
L_0066BA:
	ori.w	#0x8000,d2
	move.w	0xe(a3),d3
	lsl.w	#0x3,d3
	lea	_anims,a0
	adda.w	d3,a0
	moveq	#0x0,d3
	move.b	(a0)+,d3
	beq.s	L_0066D6
	move.w	d1,-(a7)
	move.w	d0,-(a7)
L_0066D6:
	move.w	d3,-(a7)
	move.b	(a0)+,d3
	add.w	(a0)+,d2
	lea	0x2b624.l,a0
	adda.w	0(a0,d3.w),a0
	add.w	(a0)+,d0
L_0066E8:
	add.w	(a0)+,d1
	bsr.w	queue_sprite_hw_lim
	add.w	(a0)+,d0
	bpl.s	L_0066E8
	move.w	(a7)+,d0
	beq.s	L_006710
	lea	0x2b63c.l,a0
	adda.w	0(a0,d0.w),a0
	move.w	(a7)+,d0
	move.w	(a7)+,d1
	add.w	(a0)+,d0
	add.w	(a0)+,d1
	andi.w	#0x8000,d2
	bra.w	queue_sprite_hw_lim
L_006710:
	rts
; _DrawTargetMarkers (006712): C: DrawTargetMarkers(): for each pad with a marker on, draw_target_marker
; on its target.
_DrawTargetMarkers:
	tst.b	_marker_on.w
	beq.s	L_00672C
	move.w	_marker_target.w,d0
	beq.s	L_00672C
	move.w	_marker_range.w,d1
	movea.l	_focus_obj.w,a1
	move.w	#0x85ac,d2
	bsr.s	draw_target_marker
L_00672C:
	tst.b	_pad2_marker_on.w
	beq.s	L_00679A
	move.w	_pad2_marker_target.w,d0
	beq.s	L_00679A
	move.w	_pad2_marker_range.w,d1
	movea.l	_focus_obj2.w,a1
	move.w	#0x85b4,d2
	move.w	_pad2_marker_target.w,d0
; draw_target_marker (006748): Piece 0x6B0 on target d0 (object offset) seen from a1: tile d2, +4 when
; LineOfSight within weapon range d1 fails; off-screen targets are skipped.
draw_target_marker:
	move.w	d2,-(a7)
	lea	_objects.l,a0
	move.w	d1,-(a7)
	pea	0(a0,d0.w)
	pea	(a1)
	jsr	_LineOfSight
	addq.w	#0x4,a7
	movea.l	(a7)+,a1
	addq.w	#0x2,a7
	move.w	(a7)+,d2
	move.l	a0,d0
	bne.s	L_00676C
	addq.w	#0x4,d2
L_00676C:
	movem.w	0x4(a1),d0-d1
	asr.w	#0x4,d0
	sub.w	_view_org_x.w,d0
	cmpi.w	#0x140,d0
	bcc.s	L_00679A
	asr.w	#0x5,d1
	sub.w	_view_org_y.w,d1
	cmpi.w	#0xc8,d1
	bcc.s	L_00679A
	addi.w	#0x78,d0
	addi.w	#0x68,d1
	lea	0x6b0.w,a0
	bra.w	queue_sprite_hw_lim
L_00679A:
	rts
; _Square (00679C): C: Square(n) = n * n.
_Square:
	move.w	0x4(a7),d0
	muls.w	d0,d0
	rts
; sqrt_small (0067A4): isqrt of 0-16.
sqrt_small:
	.byte	0x00,0x00,0x00,0x01,0x00,0x01,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x03
	.byte	0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x04,0x00,0x04,0x00,0x04
	.byte	0x00,0x04
; _Sqrt (0067C6): C: Sqrt(n) -> isqrt.
_Sqrt:
	move.l	0x4(a7),d0
; isqrt (0067CA): Integer square root of the long d0 (Newton iterations; sqrt_small below 17, 0x7D00
; above 0x3A980000).
isqrt:
	move.l	d4,-(a7)
	move.l	d3,-(a7)
	cmpi.l	#0x7d00,d0
	bgt.s	L_006826
	moveq	#-1,d4
	tst.w	d0
	bpl.s	L_0067DE
	neg.w	d0
L_0067DE:
	cmpi.w	#0x10,d0
	ble.s	L_006812
	move.w	d0,d1
	move.w	d1,d3
	move.w	#0x7f,d2
L_0067EC:
	ext.l	d1
	divu.w	d2,d1
	cmp.w	d0,d1
	beq.s	L_006804
	cmp.w	d1,d4
	beq.s	L_00680A
	move.w	d0,d4
	move.w	d1,d0
	add.w	d1,d2
	asr.w	#0x1,d2
	move.w	d3,d1
	bra.s	L_0067EC
L_006804:
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
L_00680A:
	move.w	d1,d0
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
L_006812:
	move.l	a4,d1
	lea	sqrt_small(pc),a4
	asl.w	#0x1,d0
	move.w	0(a4,d0.w),d0
	movea.l	d1,a4
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
L_006826:
	cmpi.l	#0x3a980000,d0
	bgt.s	L_006876
	move.l	d0,d1
	move.l	d0,d3
	move.l	#0x7530,d2
	divu.w	d2,d1
	ext.l	d1
	add.l	d1,d2
	asr.l	#0x1,d2
	move.w	d1,d4
	move.l	d3,d1
	divu.w	d2,d1
	ext.l	d1
	add.l	d1,d2
	asr.l	#0x1,d2
	move.w	d1,d0
	move.l	d3,d1
L_006850:
	divu.w	d2,d1
	ext.l	d1
	cmp.w	d0,d1
	beq.s	L_006868
	cmp.w	d1,d4
	beq.s	L_00686E
	move.l	d0,d4
	move.l	d1,d0
	add.l	d1,d2
	asr.l	#0x1,d2
	move.l	d3,d1
	bra.s	L_006850
L_006868:
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
L_00686E:
	move.l	d1,d0
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
L_006876:
	move.w	#0x7d00,d0
	move.l	(a7)+,d3
	move.l	(a7)+,d4
	rts
	.byte	0x4e,0x75
; _MemClear (006882): C: MemClear(p, n): clear n bytes (by longs, words or bytes, by n's alignment).
_MemClear:
	moveq	#0x0,d0
	movea.l	0x4(a7),a0
	move.l	0x8(a7),d2
	ble.s	L_0068C6
	andi.w	#0x3,d2
	beq.s	L_0068B8
	andi.w	#0x1,d2
	beq.s	L_0068A8
	move.l	0x8(a7),d2
	subq.w	#0x1,d2
L_0068A0:
	move.b	d0,(a0)+
	dbra	d2,L_0068A0
	bra.s	L_0068C6
L_0068A8:
	move.l	0x8(a7),d2
	lsr.l	#0x1,d2
	subq.w	#0x1,d2
L_0068B0:
	move.w	d0,(a0)+
	dbra	d2,L_0068B0
	bra.s	L_0068C6
L_0068B8:
	move.l	0x8(a7),d2
	lsr.l	#0x2,d2
	subq.w	#0x1,d2
L_0068C0:
	move.l	d0,(a0)+
	dbra	d2,L_0068C0
L_0068C6:
	rts
; _MemCopy (0068C8): C: MemCopy(src, dst, n): copy n bytes (by longs, words or bytes, by n's alignment).
_MemCopy:
	movea.l	0x4(a7),a0
	movea.l	0x8(a7),a1
	move.l	0xc(a7),d2
	ble.s	L_00690E
	andi.w	#0x3,d2
	beq.s	L_006900
	andi.w	#0x1,d2
	beq.s	L_0068F0
	move.l	0xc(a7),d2
	subq.w	#0x1,d2
L_0068E8:
	move.b	(a0)+,(a1)+
	dbra	d2,L_0068E8
	bra.s	L_00690E
L_0068F0:
	move.l	0xc(a7),d2
	lsr.l	#0x1,d2
	subq.w	#0x1,d2
L_0068F8:
	move.w	(a0)+,(a1)+
	dbra	d2,L_0068F8
	bra.s	L_00690E
L_006900:
	move.l	0xc(a7),d2
	lsr.l	#0x2,d2
	subq.w	#0x1,d2
L_006908:
	move.l	(a0)+,(a1)+
	dbra	d2,L_006908
L_00690E:
	rts
; _Angle (006910): C: Angle(dx, dy): direction 0-255 of (dx, dy) (0 = +y, 64 = +x), from atan_table.
_Angle:
	moveq	#0x0,d0
	moveq	#0x0,d1
	move.w	0x4(a7),d0
	bne.s	L_006924
	move.w	0x6(a7),d1
	bne.s	L_006928
	moveq	#0x0,d0
	rts
L_006924:
	move.w	0x6(a7),d1
L_006928:
	neg.w	d1
	tst.w	d0
	bmi.s	L_006988
	tst.w	d1
	bmi.s	L_006962
	cmp.w	d1,d0
	blt.s	L_00694C
	exg.l	d0,d1
	lsl.l	#0x8,d0
	divu.w	d1,d0
	lea	atan_table(pc),a0
	add.w	d0,d0
	move.w	0(a0,d0.w),d0
	addi.w	#0x40,d0
	rts
L_00694C:
	lsl.l	#0x8,d0
	divu.w	d1,d0
	lea	atan_table(pc),a0
	add.w	d0,d0
	move.w	0(a0,d0.w),d0
	neg.w	d0
	addi.w	#0x80,d0
	rts
L_006962:
	neg.w	d1
	cmp.w	d1,d0
	blt.s	L_00697C
	exg.l	d0,d1
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	neg.w	d0
	addi.w	#0x40,d0
	rts
L_00697C:
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	rts
L_006988:
	neg.w	d0
	tst.w	d1
	bmi.s	L_0069B6
	cmp.w	d1,d0
	blt.s	L_0069A6
	exg.l	d0,d1
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	neg.w	d0
	addi.w	#0xc0,d0
	rts
L_0069A6:
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	addi.w	#0x80,d0
	rts
L_0069B6:
	neg.w	d1
	cmp.w	d1,d0
	blt.s	L_0069CE
	exg.l	d0,d1
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	addi.w	#0xc0,d0
	rts
L_0069CE:
	lsl.l	#0x8,d0
	divu.w	d1,d0
	add.w	d0,d0
	move.w	atan_table(pc,d0.w),d0
	neg.w	d0
	addi.w	#0x100,d0
	andi.w	#0xff,d0
	rts
; atan_table (0069E4): atan(n / 256) for n = 0-256, in 1/256 turns.
atan_table:
	.byte	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01
	.byte	0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x01,0x00,0x02,0x00,0x02,0x00,0x02
	.byte	0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03,0x00,0x03
	.byte	0x00,0x03,0x00,0x03,0x00,0x04,0x00,0x04,0x00,0x04,0x00,0x04,0x00,0x04,0x00,0x04
	.byte	0x00,0x05,0x00,0x05,0x00,0x05,0x00,0x05,0x00,0x05,0x00,0x05,0x00,0x06,0x00,0x06
	.byte	0x00,0x06,0x00,0x06,0x00,0x06,0x00,0x06,0x00,0x06,0x00,0x07,0x00,0x07,0x00,0x07
	.byte	0x00,0x07,0x00,0x07,0x00,0x07,0x00,0x08,0x00,0x08,0x00,0x08,0x00,0x08,0x00,0x08
	.byte	0x00,0x08,0x00,0x08,0x00,0x09,0x00,0x09,0x00,0x09,0x00,0x09,0x00,0x09,0x00,0x09
	.byte	0x00,0x09,0x00,0x0a,0x00,0x0a,0x00,0x0a,0x00,0x0a,0x00,0x0a,0x00,0x0a,0x00,0x0b
	.byte	0x00,0x0b,0x00,0x0b,0x00,0x0b,0x00,0x0b,0x00,0x0b,0x00,0x0b,0x00,0x0c,0x00,0x0c
	.byte	0x00,0x0c,0x00,0x0c,0x00,0x0c,0x00,0x0c,0x00,0x0c,0x00,0x0d,0x00,0x0d,0x00,0x0d
	.byte	0x00,0x0d,0x00,0x0d,0x00,0x0d,0x00,0x0d,0x00,0x0e,0x00,0x0e,0x00,0x0e,0x00,0x0e
	.byte	0x00,0x0e,0x00,0x0e,0x00,0x0e,0x00,0x0f,0x00,0x0f,0x00,0x0f,0x00,0x0f,0x00,0x0f
	.byte	0x00,0x0f,0x00,0x0f,0x00,0x0f,0x00,0x10,0x00,0x10,0x00,0x10,0x00,0x10,0x00,0x10
	.byte	0x00,0x10,0x00,0x10,0x00,0x11,0x00,0x11,0x00,0x11,0x00,0x11,0x00,0x11,0x00,0x11
	.byte	0x00,0x11,0x00,0x11,0x00,0x12,0x00,0x12,0x00,0x12,0x00,0x12,0x00,0x12,0x00,0x12
	.byte	0x00,0x12,0x00,0x13,0x00,0x13,0x00,0x13,0x00,0x13,0x00,0x13,0x00,0x13,0x00,0x13
	.byte	0x00,0x13,0x00,0x14,0x00,0x14,0x00,0x14,0x00,0x14,0x00,0x14,0x00,0x14,0x00,0x14
	.byte	0x00,0x14,0x00,0x14,0x00,0x15,0x00,0x15,0x00,0x15,0x00,0x15,0x00,0x15,0x00,0x15
	.byte	0x00,0x15,0x00,0x15,0x00,0x16,0x00,0x16,0x00,0x16,0x00,0x16,0x00,0x16,0x00,0x16
	.byte	0x00,0x16,0x00,0x16,0x00,0x16,0x00,0x17,0x00,0x17,0x00,0x17,0x00,0x17,0x00,0x17
	.byte	0x00,0x17,0x00,0x17,0x00,0x17,0x00,0x17,0x00,0x18,0x00,0x18,0x00,0x18,0x00,0x18
	.byte	0x00,0x18,0x00,0x18,0x00,0x18,0x00,0x18,0x00,0x18,0x00,0x19,0x00,0x19,0x00,0x19
	.byte	0x00,0x19,0x00,0x19,0x00,0x19,0x00,0x19,0x00,0x19,0x00,0x19,0x00,0x1a,0x00,0x1a
	.byte	0x00,0x1a,0x00,0x1a,0x00,0x1a,0x00,0x1a,0x00,0x1a,0x00,0x1a,0x00,0x1a,0x00,0x1a
	.byte	0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1b
	.byte	0x00,0x1b,0x00,0x1b,0x00,0x1b,0x00,0x1c,0x00,0x1c,0x00,0x1c,0x00,0x1c,0x00,0x1c
	.byte	0x00,0x1c,0x00,0x1c,0x00,0x1c,0x00,0x1c,0x00,0x1c,0x00,0x1d,0x00,0x1d,0x00,0x1d
	.byte	0x00,0x1d,0x00,0x1d,0x00,0x1d,0x00,0x1d,0x00,0x1d,0x00,0x1d,0x00,0x1d,0x00,0x1d
	.byte	0x00,0x1d,0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1e
	.byte	0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1e,0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f
	.byte	0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f,0x00,0x1f
	.byte	0x00,0x20
; strlen_a0 (006BE6): Length of the string a0 in d0.
strlen_a0:
	move.l	a0,d0
L_006BE8:
	tst.b	(a0)+
	bne.s	L_006BE8
	subq.w	#0x1,a0
	suba.l	d0,a0
	exg.l	d0,a0
	rts
; fill_longs (006BF4): Fill (d1 + 1) x 256 bytes at a0 with the long d0.
fill_longs:
	move.l	d0,d3
	move.l	d0,d4
	move.l	d0,d5
	move.l	d0,d6
	move.l	d0,d7
	movea.l	d0,a1
	movea.l	d0,a2
	moveq	#0x20,d2
L_006C04:
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	movem.l	d0/d3-d7/a1-a2,(a0)
	adda.w	d2,a0
	dbra	d1,L_006C04
	rts
; unpack_tiles_at (006C3A): Unpack the packed tiles at a1 (word length first) to VRAM tile d0. Out: d0 =
; tiles written.
unpack_tiles_at:
	move.w	d0,-(a7)
	moveq	#0x0,d0
	move.w	(a1)+,d0
	moveq	#0x0,d1
	move.w	(a7)+,d1
	lsl.w	#0x5,d1
	bsr.w	unpack_to_vram
	moveq	#0x1f,d0
	add.w	d1,d0
	lsr.w	#0x5,d0
	rts
; unpack_tiles (006C52): Unpack the packed tiles at a1 to the next free VRAM tiles (vram_alloc). Out: d0
; = first tile.
unpack_tiles:
	moveq	#0x0,d0
	move.w	(a1)+,d0
	moveq	#0x0,d1
	move.w	_vram_next.w,d1
	lsl.w	#0x5,d1
	bsr.w	unpack_to_vram
	moveq	#0x1f,d0
	add.w	d1,d0
	lsr.w	#0x5,d0
	bra.w	vram_alloc
; unpack_tiles_map_rel (006C6C): unpack_tiles_map with the map at a1 + (a1) (unused).
unpack_tiles_map_rel:
	movea.l	a1,a2
	adda.w	(a1)+,a2
; unpack_tiles_map (006C70): Unpack tiles a1 to free VRAM and the packed map a2 into a0, adding the
; first tile to its cells. Out: d0 = first tile, d1 = map cells.
unpack_tiles_map:
	pea	(a0)
	pea	(a2)
	bsr.s	unpack_tiles
	movea.l	(a7)+,a1
	movea.l	(a7),a2
	move.w	d0,-(a7)
	moveq	#0x0,d0
	move.w	(a1)+,d0
	bsr.w	unpack
	move.w	(a7)+,d2
	movea.l	(a7)+,a0
	suba.l	a0,a2
	move.w	a2,d3
	lsr.w	#0x1,d3
	move.w	d3,-(a7)
	subq.w	#0x1,d3
	moveq	#0x0,d1
	bsr.w	plane_add_from_tile_at
	move.w	d2,d0
	move.w	(a7)+,d1
	rts
; add_to_cells (006C9E): Copy 1000 cells from a1 to a0 adding d0 to each (unused).
add_to_cells:
	move.w	d0,d1
	swap	d0
	move.w	d1,d0
	move.w	#0x1f3,d2
L_006CA8:
	move.l	(a1)+,d1
	add.l	d0,d1
	move.l	d1,(a0)+
	dbra	d2,L_006CA8
	rts
