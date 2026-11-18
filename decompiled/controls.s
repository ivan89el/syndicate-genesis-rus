	.include	"hw.inc"
	.text
	.globl	_ResetControls
	.globl	_ReadControls
	.globl	set_marker_range
	.globl	pad_command
	.globl	pad_drug_menu
	.globl	pad_drug_choose
	.globl	pad_choose
	.globl	pad_move
	.globl	drive_start
	.globl	pad_idle
	.globl	cmd_stay
	.globl	cmd_stay_if_type2
	.globl	clear_marker_if
	.globl	pad_use_item
	.globl	pad_use_by_type
	.globl	targeting_on
	.globl	pick_target
	.globl	L_009D90
	.globl	octant_tests
; _ResetControls (0092B8): C: ResetControls(): pad locks and modes off, squad size 4 (2 each with two
; players), player 1 selects from agent 0, player 2 from agent 2, no last weapons, focus on agents 0 and
; 2.
_ResetControls:
	clr.l	_pad_lock.w
	clr.l	_pad2_lock.w
	moveq	#0x4,d0
	tst.b	_two_players.w
	beq.s	L_0092CA
	moveq	#0x2,d0
L_0092CA:
	move.w	d0,_squad_max.w
	moveq	#0x0,d0
	move.b	d0,_syndicates+0xd.l
	move.b	d0,_team_rec.l
	move.b	d0,_team_rec+1.l
	move.b	d0,_syndicates+0xe+0xd.l
	move.b	#0x2,_team_rec+0x35c.l
	move.b	d0,_team_rec+0x35c+1.l
	lea	_pad_lock.w,a0
	moveq	#0x3,d1
L_0092FC:
	move.l	d0,(a0)+
	dbra	d1,L_0092FC
	lea	_last_weapon.w,a0
	move.l	d0,(a0)+
	move.l	d0,(a0)+
	move.l	#_agents,_focus_obj.w
	move.l	#_agents+2*0x58,_focus_obj2.w
	rts
; _ReadControls (00931C): C: ReadControls(): latch the buttons, clear the agents' "controlled" flag
; (flags bit 15), turn each pad into its player's command (one pad steers all 4 agents in one-player
; games; with two, a dead focus agent hands over to pad 2) and set the marker ranges.
_ReadControls:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	_LatchPadState
	moveq	#0x7f,d0
	lea	_agents+8.l,a0
	and.b	d0,(a0)
	and.b	d0,0x58(a0)
	and.b	d0,0xb0(a0)
	and.b	d0,0x108(a0)
	lea	_pad_new.w,a6
	lea	_syndicates.l,a5
	lea	_team_rec.l,a4
	tst.b	_two_players.w
	bne.s	L_009374
	bsr.w	pad_command
	bsr.w	set_marker_range
	move.b	_team_rec.l,_team_rec+0x35c.l
	move.b	_team_rec+1.l,_team_rec+0x35c+1.l
	move.b	_pad2_group_speed.w,_group_speed.w
	bra.s	L_0093AA
L_009374:
	bsr.w	pad_command
	bsr.w	set_marker_range
	move.b	_pad2_group_speed.w,_group_speed.w
	lea	_pad2_new.w,a6
	lea	_syndicates+0xe.l,a5
	lea	_team_rec+0x35c.l,a4
	bsr.w	pad_command
	bsr.w	set_marker_range
	movea.l	_focus_obj.w,a0
	tst.w	0x12(a0)
	bpl.s	L_0093AA
	move.l	_focus_obj2.w,_focus_obj.w
L_0093AA:
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; set_marker_range (0093B0): _marker_range of pad a6 = range of the focus agent's held weapon
; (_weapon_range by type), 0 if none.
set_marker_range:
	lea	_objects.l,a0
	move.w	0x40(a3),d0
	beq.s	L_0093CE
	move.b	0x17(a0,d0.w),d0
	ext.w	d0
	add.w	d0,d0
	lea	_weapon_range,a1
	move.w	0(a1,d0.w),d0
L_0093CE:
	move.w	d0,0x2964(a6)
	rts
; pad_command (0093D4): Turn pad a6 (state at a6 + 0x2954: _pad_lock, _marker_on, _group_mode,
; _marker_target, drug choice) into command a5 (struct syndicate: arg0/arg1, op at +0xD, carried out by
; PlayerCommand; +0x20 = the whole group) for the agent a3 selected in team record a4 (a dead one passes
; to the next living agent). Start+A: toggle group mode (ops 0x23 / 0x38), or leave a stopped vehicle
; (op 0x19); Start+B: op 0xA with the held item. Button combinations: A+B+C op 0x10, A+B op 0x11 with
; targeting, B+C op 0x1C, A+C op 0xF with targeting. A held: drug menu (pad_drug_menu); B held: choose
; item or agent (pad_choose); C: fire at the marker target or ahead (op 8, repeat delay by weapon), or
; use the item (pad_use_item); nothing: movement (pad_move).
pad_command:
	st.b	_pad2_group_speed.w
L_0093D8:
	moveq	#0x0,d0
	move.b	(a4),d0
	add.b	0x1(a4),d0
	lea	_last_weapon.w,a2
	add.w	d0,d0
	adda.w	d0,a2
	mulu.w	#0x2c,d0
	lea	_agents.l,a3
	adda.w	d0,a3
	tst.w	0x12(a3)
	bpl.s	L_009436
	st.b	0x2954(a6)
	st.b	0x2955(a6)
	clr.b	0x2956(a6)
	moveq	#0x0,d0
	move.b	(a4),d0
	mulu.w	#0x58,d0
	lea	_agents-0x58+0x12.l,a3
	adda.w	d0,a3
	move.w	_squad_max.w,d1
	subq.w	#0x1,d1
L_00941C:
	adda.w	#0x58,a3
	tst.w	(a3)
	dbpl	d1,L_00941C
	not.w	d1
	bpl.w	pad_command_done
	add.w	_squad_max.w,d1
	move.b	d1,0x1(a4)
	bra.s	L_0093D8
L_009436:
	tst.b	(a6)
	bne.s	L_00943E
	clr.b	0x2954(a6)
L_00943E:
	bset.b	#0x7,0x8(a3)
	move.l	a3,0x2974(a6)
	tst.b	0x8(a6)
	beq.w	L_009536
	bpl.w	L_009534
	moveq	#0x6,d0
	and.b	_game_flags.l,d0
	beq.s	L_00946C
	move.l	#0xffffff,d0
	and.l	0x8(a6),d0
	beq.w	L_009534
L_00946C:
	move.b	#0x7f,0x8(a6)
	tst.b	0x11(a6)
	beq.s	L_0094E0
	move.b	#0x7f,0x11(a6)
	tst.b	0x12(a6)
	bne.w	L_009534
	tst.b	0x13(a6)
	bne.w	L_009534
	tst.w	0x24(a3)
	beq.s	L_0094B2
	tst.b	0x50(a3)
	bne.w	L_009776
	st.b	0x2955(a6)
	move.w	#0x12,_hud_msg.l
	move.b	#0x19,0xd(a5)
	bra.w	L_009776
L_0094B2:
	move.l	0x4(a3),(a5)
	tst.b	0x2957(a6)
	seq.b	0x2957(a6)
	bne.s	L_0094D0
	move.w	#0x1,_hud_msg.l
	move.b	#0x23,0xd(a5)
	rts
L_0094D0:
	move.w	#0x2,_hud_msg.l
	move.b	#0x38,0xd(a5)
	rts
L_0094E0:
	tst.b	0x12(a6)
	beq.s	L_009534
	move.b	#0x7f,0x12(a6)
	tst.b	0x13(a6)
	bne.s	L_009534
	tst.w	0x24(a3)
	bne.s	L_009534
	move.w	0x40(a3),d0
	bne.s	L_009502
	move.w	(a2),d0
	beq.s	L_009534
L_009502:
	tst.b	0x17(a3)
	bne.s	L_009534
	tst.b	0x54(a3)
	bne.s	L_009534
	move.w	d0,(a5)
	move.b	#0xa,0xd(a5)
	st.b	0x2955(a6)
	lea	_objects.l,a0
	move.w	0x1a(a0,d0.w),d0
	bne.s	L_00952A
	move.w	0x36(a3),d0
L_00952A:
	move.w	d0,(a2)
	move.w	#0x8,_hud_msg.l
L_009534:
	rts
L_009536:
	move.b	0x11(a6),d0
	beq.s	L_00959E
	move.b	0x12(a6),d1
	beq.w	L_0095D2
	move.b	0x13(a6),d2
	beq.s	L_009576
	or.b	d2,d1
	or.b	d1,d0
	bpl.w	L_009776
	move.b	#0x7f,0x11(a6)
	move.b	#0x7f,0x12(a6)
	move.b	#0x7f,0x13(a6)
	move.w	#0x13,_hud_msg.l
	move.b	#0x10,0xd(a5)
	bra.w	L_009776
L_009576:
	or.b	d1,d0
	bpl.w	L_009776
	move.b	#0x7f,0x11(a6)
	move.b	#0x7f,0x12(a6)
	bsr.w	targeting_on
	move.w	#0x3,_hud_msg.l
	move.b	#0x11,0xd(a5)
	bra.w	L_009776
L_00959E:
	move.b	0x12(a6),d1
	beq.s	L_009600
	move.b	0x13(a6),d2
	beq.s	L_009600
	or.b	d2,d1
	bpl.w	L_009776
	move.b	#0x7f,0x12(a6)
	move.b	#0x7f,0x13(a6)
	clr.b	0x2956(a6)
	move.w	#0x5,_hud_msg.l
	move.b	#0x1c,0xd(a5)
	bra.w	L_009776
L_0095D2:
	move.b	0x13(a6),d2
	beq.s	L_009600
	or.b	d2,d0
	bpl.w	L_009776
	move.b	#0x7f,0x11(a6)
	move.b	#0x7f,0x13(a6)
	bsr.w	targeting_on
	move.w	#0x4,_hud_msg.l
	move.b	#0xf,0xd(a5)
	bra.w	L_009776
L_009600:
	tst.b	0x11(a6)
	beq.s	L_009646
	bmi.s	L_009638
	moveq	#0x3,d0
	and.b	_clock+2.w,d0
	addi.w	#0x9,d0
	move.w	d0,_hud_msg.l
	move.b	0x2954(a6),d0
	bmi.w	pad_command_done
	sub.b	_frame_time+1.w,d0
	move.b	d0,0x2954(a6)
	bgt.w	pad_command_done
	clr.b	0x2954(a6)
	bsr.w	pad_drug_menu
	bra.w	L_009776
L_009638:
	move.b	#0x7f,0x11(a6)
	st.b	0x2954(a6)
	bra.w	L_009776
L_009646:
	tst.b	0x12(a6)
	beq.w	L_0096CE
	lea	0x12(a6),a1
	bmi.w	L_00969C
	moveq	#0x3,d0
	and.b	_clock+2.w,d0
	addi.w	#0xd,d0
	move.w	d0,_hud_msg.l
	tst.b	0x2954(a6)
	bne.w	pad_command_done
	move.b	(a6),d0
	beq.w	pad_command_done
	moveq	#0xc,d1
	and.b	d0,d1
	beq.s	L_009688
	cmp.b	d0,d1
	bne.w	pad_command_done
	bsr.w	pad_choose
	bra.w	pad_command_done
L_009688:
	move.w	(a2),d1
	beq.w	L_009776
	lea	_objects.l,a0
	bsr.w	pad_choose
	bra.w	L_0096AA
L_00969C:
	move.b	#0x7f,0x12(a6)
	st.b	0x2954(a6)
	bra.w	pad_command_done
L_0096AA:
	st.b	0x2954(a6)
	move.w	(a2),d0
	beq.w	pad_command_done
	bsr.w	pad_use_item
	bra.w	L_009776
; cmd_0B_unused (0096BC): Lock the pad, targeting off, op 0xB (unreferenced).
cmd_0B_unused:
	st.b	0x2954(a6)
	clr.b	0x2956(a6)
	move.b	#0xb,0xd(a5)
	bra.w	L_009776
L_0096CE:
	tst.b	0x2956(a6)
	beq.s	L_009732
	movem.l	a2/a4-a5,-(a7)
	lea	_objects.l,a0
	move.w	0x295c(a6),d2
	beq.s	L_00972A
	tst.w	0x12(a0,d2.w)
	bmi.s	L_00972A
	move.w	0x24(a0,d2.w),d4
	beq.s	L_0096F6
	tst.w	0x26(a0,d4.w)
	bne.s	L_00972A
L_0096F6:
	moveq	#0x10,d4
	add.b	0x18(a3),d4
	lsr.b	#0x5,d4
	add.w	d4,d4
	lea	octant_tests(pc),a2
	adda.w	0(a2,d4.w),a2
	lea	L_00972E(pc),a4
	lea	L_00972A(pc),a5
	movem.w	0x4(a0,d2.w),d0-d1
	sub.w	0x4(a3),d0
	sub.w	0x6(a3),d1
	movem.w	d0-d1,-(a7)
	bsr.w	_Angle
	addq.w	#0x4,a7
	jmp	(a2)
L_00972A:
	bsr.w	pick_target
L_00972E:
	movem.l	(a7)+,a2/a4-a5
L_009732:
	tst.b	0x13(a6)
	beq.s	L_009772
	bmi.s	L_00974E
	tst.b	0x2956(a6)
	beq.w	pad_command_done
	bsr.w	pad_retarget
	lea	0x13(a6),a1
	bra.w	L_009792
L_00974E:
	tst.b	0x2956(a6)
	beq.s	L_009762
	move.b	#0x7f,0x13(a6)
	lea	0x13(a6),a1
	bra.w	pad_fire
L_009762:
	st.b	0x2954(a6)
	move.w	(a2),d0
	beq.w	pad_fire
	bsr.w	pad_use_by_type
	bra.s	L_009776
L_009772:
	bsr.w	pad_move
L_009776:
	tst.b	0x2957(a6)
	beq.s	pad_command_done
	tst.w	0x24(a3)
	beq.s	L_00978A
	cmpi.b	#0x3,0xd(a5)
	beq.s	pad_command_done
L_00978A:
	addi.b	#0x20,0xd(a5)
; pad_command_done (009790): Return.
pad_command_done:
	rts
L_009792:
	cmpi.b	#0x7f,(a1)
	bcc.s	L_0097A0
	move.w	_frame_time.w,d0
	sub.b	d0,(a1)
	ble.s	pad_fire
L_0097A0:
	rts
; pad_fire (0097A2): Fire (op 8) at the marker target, or at the point 32 steps ahead; the button repeat
; delay comes from fire_delay by weapon type.
pad_fire:
	lea	_objects.l,a0
	move.w	0x40(a3),d0
	beq.s	L_0097FC
	moveq	#0x0,d1
	move.b	0x17(a0,d0.w),d1
	move.b	fire_delay(pc,d1.w),(a1)
	cmpi.b	#0xb,d1
	beq.s	L_0097F2
	cmpi.b	#0x11,d1
	beq.s	L_0097F2
L_0097C4:
	move.w	0x295c(a6),d0
	beq.s	L_0097D0
	move.l	0x4(a0,d0.w),(a5)
	bra.s	L_0097F2
L_0097D0:
	move.b	0x18(a3),d0
	lea	L_00575C(pc),a0
	add.w	d0,d0
	adda.w	d0,a0
	move.w	(a0),d0
	move.w	0x220(a0),d1
	lsl.w	#0x5,d0
	lsl.w	#0x5,d1
	add.w	0x4(a3),d0
	add.w	0x6(a3),d1
	movem.w	d0-d1,(a5)
L_0097F2:
	move.b	#0x8,0xd(a5)
	bra.w	L_009776
L_0097FC:
	move.b	#0x7f,(a1)
	bra.s	L_0097C4
	.byte	0x1b,0x7c,0x00,0x16,0x00,0x0d,0x60,0x00,0xff
; fire_delay (00980B): Button repeat delay by held weapon type.
fire_delay:
	.byte	0x6c,0x7f,0x7f,0x7f,0x7f,0x21,0x32,0x7f,0x32,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f
	.byte	0x7f,0x7f,0x7f,0x7f,0x7f
; cmd_use_unused (009820): Op 0xA with item d0 and targeting off, like Start+B (unreferenced).
cmd_use_unused:
	tst.b	0x17(a3)
	bne.w	pad_command_done
	tst.b	0x54(a3)
	bne.w	pad_command_done
	move.w	d0,(a5)
	move.b	#0xa,0xd(a5)
	st.b	0x2955(a6)
	lea	_objects.l,a0
	move.w	0x1a(a0,d0.w),d0
	bne.s	L_00984C
	move.w	0x36(a3),d0
L_00984C:
	move.w	d0,(a2)
	clr.b	0x2956(a6)
	bra.w	pad_command_done
	.byte	0x42,0x2e,0x29,0x56,0x60,0x00,0xff,0x34
; pad_drug_menu (00985E): A held: up/down raise or lower the chosen drug by 0x20 (ops 0xC, 0xE, 0xD with
; the new level), left/right choose adrenaline, perception or intelligence.
pad_drug_menu:
	moveq	#0xc,d0
	and.b	(a6),d0
	cmp.b	(a6),d0
	beq.s	pad_drug_choose
	tst.b	d0
	bne.s	L_0098E2
	move.b	(a6),d0
	beq.s	L_0098E2
	move.w	0x295e(a6),d1
	movea.w	drug_level_ofs(pc,d1.w),a0
	subq.b	#0x2,d0
	bcs.s	L_00988A
	bhi.s	L_0098E2
	move.b	0(a3,a0.w),d0
	subi.b	#0x20,d0
	bcc.s	L_009894
	moveq	#0x0,d0
	bra.s	L_009894
L_00988A:
	moveq	#0x20,d0
	add.b	0(a3,a0.w),d0
	bcc.s	L_009894
	st.b	d0
L_009894:
	move.w	d0,0x2(a5)
	move.b	0x1(a4),d0
	move.w	d0,(a5)
	move.b	L_0098AF(pc,d1.w),0xd(a5)
	move.b	#0x21,0x2954(a6)
	rts
; drug_level_ofs (0098AC): Offset of each drug's level in the person (adrenaline, perception,
; intelligence), and the op that sets it.
drug_level_ofs:
	.byte	0x00,0x45,0x00
L_0098AF:
	.byte	0x0c,0x00,0x4d,0x00,0x0e,0x00,0x49,0x00,0x0d
; pad_drug_choose (0098B8): Left/right: previous/next drug.
pad_drug_choose:
	move.w	d0,d1
	beq.s	L_0098E2
	move.w	0x295e(a6),d1
	cmpi.b	#0x8,d0
	bcs.s	L_0098D4
	bhi.s	L_0098E2
	addq.w	#0x4,d1
	cmpi.b	#0xc,d1
	bcs.s	L_0098DA
	moveq	#0x8,d1
	bra.s	L_0098DA
L_0098D4:
	subq.w	#0x4,d1
	bcc.s	L_0098DA
	moveq	#0x0,d1
L_0098DA:
	move.w	d1,0x295e(a6)
	st.b	0x2954(a6)
L_0098E2:
	rts
; pad_choose (0098E4): B held: up/down step through the carried items (in a vehicle: the riders),
; left/right select the previous/next living agent (op 6).
pad_choose:
	tst.w	0x24(a3)
	beq.s	L_0098F8
	tst.b	0x2957(a6)
	beq.s	L_0098F8
	moveq	#0xc,d0
	and.b	(a6),d0
	beq.s	L_009904
	bra.s	L_009940
L_0098F8:
	moveq	#0xc,d0
	and.b	(a6),d0
	cmp.b	(a6),d0
	beq.s	pad_select_agent
	tst.b	d0
	bne.s	L_009940
L_009904:
	move.b	(a6),d0
	beq.s	L_009940
	lea	_objects.l,a0
	subq.b	#0x2,d0
	bcs.s	L_009922
	bhi.s	L_009940
	move.w	(a2),d0
	move.w	0x1a(a0,d0.w),d0
	bne.s	L_00993A
	move.w	0x36(a3),d0
	bra.s	L_00993A
L_009922:
	move.w	(a2),d0
	move.w	0x1c(a0,d0.w),d0
	cmpi.w	#0x3442,d0
	bcc.s	L_00993A
	move.w	0x36(a3),d1
L_009932:
	move.w	d1,d0
	move.w	0x1a(a0,d0.w),d1
	bne.s	L_009932
L_00993A:
	move.w	d0,(a2)
	st.b	0x2954(a6)
L_009940:
	rts
; pad_select_agent (009942): Select the previous/next living agent (op 6).
pad_select_agent:
	move.w	d0,d1
	beq.s	L_009940
	lea	_agents+0x12.l,a0
	moveq	#0x58,d2
	move.b	(a4),d1
	mulu.w	d1,d2
	adda.w	d2,a0
	move.w	_squad_max.w,d2
	move.b	0x1(a4),d1
	cmpi.b	#0x8,d0
	bcs.s	L_00997E
	bhi.s	L_009940
L_009964:
	addq.w	#0x1,d1
	cmp.w	_squad_max.w,d1
	bcs.s	L_00996E
	moveq	#0x0,d1
L_00996E:
	moveq	#0x58,d0
	mulu.w	d1,d0
	tst.w	0(a0,d0.w)
	bpl.s	L_009994
	subq.w	#0x1,d2
	bne.s	L_009964
	bra.s	L_009994
L_00997E:
	subq.w	#0x1,d1
	bcc.s	L_009986
	add.w	_squad_max.w,d1
L_009986:
	moveq	#0x58,d0
	mulu.w	d1,d0
	tst.w	0(a0,d0.w)
	bpl.s	L_009994
	subq.w	#0x1,d2
	bne.s	L_00997E
L_009994:
	move.w	d1,(a5)
	move.b	#0x6,0xd(a5)
	st.b	0x2954(a6)
	rts
; pad_move (0099A2): Movement: with two players an agent off the screen walks to the screen centre (op
; 0x1B; in a vehicle leaves it); a direction walks one step that way (op 3; in a vehicle turns or
; drives, op 0x18 to stop); none: pad_idle.
pad_move:
	tst.b	_two_players.w
	beq.s	L_0099FE
	movem.w	0x4(a3),d0-d1
	lsr.w	#0x4,d0
	sub.w	_cam_x.w,d0
	cmpi.w	#0x140,d0
	bcc.s	L_0099C8
	lsr.w	#0x5,d1
	sub.w	_cam_y.w,d1
	subq.w	#0x8,d1
	cmpi.w	#0xb0,d1
	bcs.s	L_0099FE
L_0099C8:
	bclr.b	#0x7,0x8(a3)
	tst.w	0x24(a3)
	bne.s	L_0099F2
	movem.w	_cam_x.w,d0-d1
	addi.w	#0xa0,d0
	addi.w	#0x58,d1
	lsl.w	#0x4,d0
	lsl.w	#0x5,d1
	movem.w	d0-d1,(a5)
	move.b	#0x1b,0xd(a5)
	rts
L_0099F2:
	st.b	0x2955(a6)
	move.b	#0x19,0xd(a5)
	rts
L_0099FE:
	move.w	0x2(a6),d6
	bmi.w	pad_idle
	move.w	0x24(a3),d0
	beq.s	L_009A3E
	lea	_objects.l,a0
	move.b	0x18(a0,d0.w),d0
	move.b	d0,0x18(a3)
	move.b	vehicle_dir_need(pc,d6.w),d1
	beq.s	L_009A24
	cmp.b	d1,d0
	bne.s	drive_start
L_009A24:
	moveq	#0x0,d3
	bra.w	L_009B44
; vehicle_dir_need (009A2A): Vehicle heading that each pad direction keeps driving.
vehicle_dir_need:
	.byte	0x00,0xe0,0x00,0xa0,0x00,0x60,0x00,0x20
; drive_start (009A32): Start the vehicle at speed 0x10.
drive_start:
	tst.b	0x50(a3)
	bne.s	L_009A3E
	move.b	#0x10,0x50(a3)
L_009A3E:
	add.w	d6,d6
	movem.w	0x4(a3),d0-d1
	add.w	step_dx(pc,d6.w),d0
	add.w	step_dy(pc,d6.w),d1
	movem.w	d0-d1,(a5)
	move.b	#0x3,0xd(a5)
	clr.b	0x2955(a6)
	move.b	0x50(a3),d2
	beq.s	L_009A66
	move.b	d2,_pad2_group_speed.w
L_009A66:
	lsr.w	#0x4,d0
	sub.w	_cam_x.w,d0
	cmpi.w	#0x140,d0
	bcc.s	L_009A82
	lsr.w	#0x5,d1
	sub.w	_cam_y.w,d1
	subq.w	#0x8,d1
	cmpi.w	#0xb0,d1
	bcc.s	L_009A82
	rts
L_009A82:
	tst.w	0x24(a3)
	beq.w	cmd_stay
	moveq	#0x0,d3
	bra.w	L_009B44
; step_dx (009A90): Step x by pad direction.
step_dx:
	.byte	0x00,0x00,0x00,0xc0,0x00,0xc0,0x00,0xc0,0x00,0x00,0xff,0x40,0xff,0x40,0xff,0x40
; step_dy (009AA0): Step y by pad direction.
step_dy:
	.byte	0xff,0x40,0xff,0x40,0x00,0x00,0x00,0xc0,0x00,0xc0,0x00,0xc0,0x00,0x00,0xff,0x40
; pad_idle (009AB0): No direction: for the agent (in group mode the whole squad) stop (op 0x18 in a
; vehicle, op 3 on its own spot on foot); standing on an item pick it up (fewer than 8 carried), on a
; vehicle enter it (op 9).
pad_idle:
	tst.b	0x2957(a6)
	bne.s	L_009ABC
	movea.l	a3,a1
	moveq	#0x0,d3
	bra.s	L_009AD2
L_009ABC:
	moveq	#0x0,d0
	move.b	(a4),d0
	mulu.w	#0x58,d0
	lea	_agents.l,a1
	adda.w	d0,a1
	move.w	_squad_max.w,d3
	subq.w	#0x1,d3
L_009AD2:
	tst.w	0x24(a1)
	bne.s	L_009B40
	move.b	0x17(a1),d0
	bne.s	L_009B32
	tst.b	0x2955(a6)
	bne.s	cmd_stay
	moveq	#0x0,d1
	move.b	0x6(a1),d1
	move.w	d1,d0
	add.w	d0,d0
	add.w	d1,d0
	lsl.w	#0x5,d0
	move.b	0x4(a1),d1
	add.w	d1,d0
	add.w	d0,d0
	lea	_grid.l,a0
	move.w	0(a0,d0.w),d0
	beq.s	L_009B32
	lea	_objects.l,a0
L_009B0C:
	move.b	0x16(a0,d0.w),d1
	subq.b	#0x4,d1
	beq.s	L_009B54
	addq.b	#0x2,d1
	beq.s	L_009B90
L_009B18:
	move.w	0(a0,d0.w),d0
	bne.s	L_009B0C
	cmpa.l	a1,a3
	bne.s	L_009B86
	bsr.s	cmd_stay
	bra.s	L_009B86
; cmd_stay (009B26): Command: walk to the agent's own position (op 3).
cmd_stay:
	move.l	0x4(a3),(a5)
	move.b	#0x3,0xd(a5)
	rts
L_009B32:
	cmpa.l	a1,a3
	bne.s	L_009B86
	bsr.s	cmd_stay_if_type2
	bra.s	L_009B86
; cmd_stay_if_type2 (009B3A): cmd_stay when d0 = 2.
cmd_stay_if_type2:
	subq.b	#0x2,d0
	beq.s	cmd_stay
	rts
L_009B40:
	cmpa.l	a1,a3
	bne.s	L_009B86
L_009B44:
	moveq	#0x0,d0
	move.b	#0x18,0xd(a5)
	move.b	d0,0x50(a3)
	addq.w	#0x4,a7
	bra.s	L_009B86
L_009B54:
	tst.w	0x1e(a0,d0.w)
	bne.s	L_009B18
	moveq	#0x0,d2
	move.w	0x36(a1),d1
	beq.s	L_009B6E
L_009B62:
	addq.w	#0x1,d2
	move.w	0x1a(a0,d1.w),d1
	bne.s	L_009B62
	subq.w	#0x8,d2
	bcc.s	L_009B86
L_009B6E:
	move.w	d0,0x2c(a1)
	move.b	#0x5,0x17(a1)
	move.b	#0x9,0x54(a1)
	move.w	#0x7,_hud_msg.l
L_009B86:
	adda.w	#0x58,a1
	dbra	d3,L_009AD2
	rts
L_009B90:
	cmpa.l	a1,a3
	bne.s	L_009B18
	tst.w	0x1a(a0,d0.w)
	bne.w	L_009B18
	tst.w	0x12(a0,d0.w)
	bmi.w	L_009B18
	move.w	d0,(a5)
	move.w	#0x11,_hud_msg.l
	move.b	#0x9,0xd(a5)
	lea	_marker_target.w,a0
	bsr.s	clear_marker_if
	lea	_pad2_marker_target.w,a0
; clear_marker_if (009BBE): Clear marker target (a0) if it is d0.
clear_marker_if:
	cmp.w	(a0),d0
	bne.s	L_009BC4
	clr.w	(a0)
L_009BC4:
	rts
; pad_use_item (009BC6): Use item d0: types from 0xA on op 7, else pad_use_by_type.
pad_use_item:
	lea	_objects.l,a0
	cmpi.b	#0xa,0x17(a0,d0.w)
	bcs.s	L_009BE4
	move.w	d0,(a5)
	move.b	#0x7,0xd(a5)
	rts
; pad_use_by_type (009BDE): Use item d0 by its type: types 1-8 op 7 and targeting on, 0xA op 8 (unless
; destroyed), 0xB op 0xA, 0x13 nothing, others op 7.
pad_use_by_type:
	lea	_objects.l,a0
L_009BE4:
	moveq	#0x0,d1
	move.b	0x17(a0,d0.w),d1
	add.w	d1,d1
	add.w	d1,d1
L_009BEE:
	jmp	L_009BEE(pc,d1.w)
	bra.w	L_009C94
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C42
	bra.w	L_009C94
	bra.w	L_009C84
	bra.w	L_009C58
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C94
	bra.w	L_009C82
L_009C42:
	move.w	d0,(a5)
	move.b	#0x7,0xd(a5)
	bsr.w	targeting_on
	tst.w	0x36(a3)
	beq.w	pad_fire
	rts
L_009C58:
	tst.b	0x17(a3)
	bne.s	L_009C82
	tst.b	0x54(a3)
	bne.s	L_009C82
	move.w	d0,(a5)
	move.b	#0xa,0xd(a5)
	st.b	0x2955(a6)
	lea	_objects.l,a0
	move.w	0x1a(a0,d0.w),d0
	bne.s	L_009C80
	move.w	0x36(a3),d0
L_009C80:
	move.w	d0,(a2)
L_009C82:
	rts
L_009C84:
	tst.w	0x12(a0,d0.w)
	bmi.s	L_009C82
	move.w	d0,(a5)
	move.b	#0x8,0xd(a5)
	rts
L_009C94:
	clr.b	0x2956(a6)
	move.w	d0,(a5)
	move.b	#0x7,0xd(a5)
	rts
; targeting_on (009CA2): Turn targeting on and keep the marker target if it is alive and on screen, else
; pick_target.
targeting_on:
	st.b	0x2956(a6)
	lea	_objects.l,a0
	move.w	0x295c(a6),d2
	beq.s	pick_target
	tst.w	0x12(a0,d2.w)
	bmi.s	pick_target
	movem.w	0x4(a0,d2.w),d0-d1
	asr.w	#0x4,d0
	sub.w	_cam_x.w,d0
	cmpi.w	#0x140,d0
	bhi.s	pick_target
	asr.w	#0x5,d1
	sub.w	_cam_y.w,d1
	subi.w	#0x10,d1
	cmpi.w	#0xb0,d1
	bcs.s	L_009D58
; pick_target (009CDA): Marker target = the nearest person of the highest class in _onscreen_list
; (_onscreen_mask) within the octant the agent faces, if on screen; else none.
pick_target:
	move.b	_onscreen_mask.w,d3
	beq.w	L_009D90
	moveq	#0x4,d0
L_009CE4:
	lsr.b	#0x1,d0
	cmp.b	d3,d0
	bhi.s	L_009CE4
	move.w	d0,d3
	lea	_onscreen_list.w,a1
	moveq	#-1,d6
	moveq	#0x0,d2
	move.w	(a1)+,d0
	beq.w	L_009D90
	movem.l	a2/a4-a5,-(a7)
	moveq	#0x10,d4
	add.b	0x18(a3),d4
	lsr.b	#0x5,d4
	add.w	d4,d4
	lea	octant_tests(pc),a2
	adda.w	0(a2,d4.w),a2
	lea	L_009D48(pc),a4
	lea	L_009D4C(pc),a5
	subq.w	#0x4,a7
L_009D1A:
	cmp.w	d0,d3
	bne.s	L_009D4C
	move.w	(a1),d7
	lea	_objects.l,a0
	movem.w	0x4(a0,d7.w),d4-d5
	sub.w	0x4(a3),d4
	sub.w	0x6(a3),d5
	movem.w	d4-d5,(a7)
	muls.w	d4,d4
	muls.w	d5,d5
	add.l	d5,d4
	cmp.l	d6,d4
	bcc.s	L_009D4C
	bsr.w	_Angle
	jmp	(a2)
L_009D48:
	move.l	d4,d6
	move.w	d7,d2
L_009D4C:
	addq.w	#0x2,a1
	move.w	(a1)+,d0
	bne.s	L_009D1A
	addq.w	#0x4,a7
	movem.l	(a7)+,a2/a4-a5
L_009D58:
	lea	_objects.l,a0
	movem.w	0x4(a0,d2.w),d0-d1
	asr.w	#0x4,d0
	sub.w	_cam_x.w,d0
	cmpi.w	#0x140,d0
	bhi.s	L_009D90
	asr.w	#0x5,d1
	sub.w	_cam_y.w,d1
	subi.w	#0x10,d1
	cmpi.w	#0xb0,d1
	bcc.s	L_009D90
	cmp.w	0x295c(a6),d2
	beq.s	L_009D8E
	move.w	d2,0x295c(a6)
	st.b	0x2954(a6)
L_009D8E:
	rts
L_009D90:
	clr.w	0x295c(a6)
	rts
; octant_tests (009D96): By the agent's facing octant: is the angle d0 within 0x20 of it.
octant_tests:
	.word	L_009DA8-octant_tests
	.word	L_009DB4-octant_tests
	.word	L_009DBC-octant_tests
	.word	L_009DC8-octant_tests
	.word	L_009DD4-octant_tests
	.word	L_009DE0-octant_tests
	.word	L_009DEC-octant_tests
	.word	L_009DF8-octant_tests
L_009DA6:
	jmp	(a5)
L_009DA8:
	addi.b	#0x20,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DB4:
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DBC:
	subi.b	#0x20,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DC8:
	subi.b	#0x40,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DD4:
	subi.b	#0x60,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DE0:
	subi.b	#0x80,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DEC:
	subi.b	#0xa0,d0
	cmpi.b	#0x40,d0
	bcc.s	L_009DA6
	jmp	(a4)
L_009DF8:
	subi.b	#0xc0,d0
	bcs.s	L_009DA6
	jmp	(a4)
