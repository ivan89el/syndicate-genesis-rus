	.include	"hw.inc"
	.text
	.globl	load_panel_tiles
	.globl	_RefreshAgentPanel
	.globl	panel_arrow
	.globl	panel_bar
	.globl	panel_drug_bar
	.globl	_UpdateScanner
	.globl	L_008294
	.globl	L_0082AE
	.globl	scanner_dot_prio
	.globl	scanner_dot_colours
	.globl	scanner_dot_prio2
; load_panel_tiles (007C80): DMA the 9 tile groups (3 tiles each, pointers at ROM 0x2ABC4) of one agent
; panel to VRAM tiles from d1.
load_panel_tiles:
	lea	0x2abc4.l,a3
	moveq	#0x8,d3
L_007C88:
	movea.l	(a3)+,a1
	move.w	#0x30,d2
	move.w	d1,-(a7)
	bsr.w	dma_to_tile
	move.w	(a7)+,d1
	addq.w	#0x3,d1
	dbra	d3,L_007C88
	rts
; _RefreshAgentPanel (007C9E): C: RefreshAgentPanel(): redraw one of the 4 agent panels per call
; (_panel_phase), each part only when it changed (_panel_slots): portrait (ROM 0x1D0000; selected,
; unselected or dead), health bar, held or last weapon icon (ROM 0x1D0550 by type) with a dot per
; carried item (the shown one highlighted), ammo bar and the drug bars (adrenaline, perception,
; intelligence); then the selection arrow of each pad's agent (panel_arrow). VRAM addresses per part at
; ROM 0x2ABE8, 0x1B0 bytes per panel.
_RefreshAgentPanel:
	movem.l	d3-d7/a2-a6,-(a7)
	move.w	_panel_phase.w,d0
	addq.w	#0x1,d0
	andi.w	#0x3,d0
	move.w	d0,_panel_phase.w
	lea	_last_weapon.w,a3
	add.w	d0,d0
	adda.w	d0,a3
	moveq	#0x2c,d1
	mulu.w	d0,d1
	lea	_agents.l,a6
	adda.w	d1,a6
	moveq	#0x4,d1
	mulu.w	d0,d1
	lea	_panel_slots.w,a5
	adda.w	d1,a5
	move.w	#0x1b0,d7
	mulu.w	d0,d7
	swap	d7
	lea	0x2abe8.l,a4
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	bset.b	#0x7,_vbl_refresh.w
	move.l	(a4)+,d6
	tst.w	0x12(a6)
	bmi.s	L_007D2C
	move.w	_panel_phase.w,d3
	add.w	d3,d3
	add.w	_panel_phase.w,d3
	lsl.w	#0x6,d3
	addi.w	#0x120,d3
	tst.b	_two_players.w
	beq.s	L_007D12
	cmpi.w	#0x2,_panel_phase.w
	bcc.s	L_007D20
L_007D12:
	cmpa.l	_focus_obj.w,a6
	beq.s	L_007D2E
	tst.b	_group_mode.w
	beq.s	L_007D2C
	bra.s	L_007D2E
L_007D20:
	cmpa.l	_focus_obj2.w,a6
	beq.s	L_007D2E
	tst.b	_pad2_group_mode.w
	bne.s	L_007D2E
L_007D2C:
	moveq	#0x0,d3
L_007D2E:
	cmp.w	(a5)+,d3
	beq.w	L_007E1A
	move.w	d3,-0x2(a5)
	clr.w	(a5)
	lea	0x1d0000.l,a1
	adda.w	d3,a1
	move.l	d7,d1
	swap	d1
	add.l	d6,d1
	move.w	#0x30,d2
	lea	0xc00004.l,a0
	bsr.w	dma_vram
	adda.w	#0x60,a1
	cmpi.w	#0x120,d3
	bcc.s	L_007D66
	lea	0x1d04e0.l,a1
L_007D66:
	addi.w	#0x300,d1
	bsr.w	dma_vram
	move.l	(a4),d6
	add.l	d7,d6
	move.l	#0xaaaaaaaa,d2
	cmpi.w	#0x120,d3
	bcs.s	L_007D90
	lea	0x2ac0c.l,a1
	move.w	_panel_phase.w,d2
	add.w	d2,d2
	add.w	d2,d2
	move.l	0(a1,d2.w),d2
L_007D90:
	lea	-0x4(a0),a1
	moveq	#0x54,d0
	moveq	#0xc,d1
	move.l	d6,(a0)
	swap	d6
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d1,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	add.w	d0,d6
	move.w	d6,(a0)
	move.l	d2,(a1)
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_007E14
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_007E10
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_007E10:
	movem.l	(a7)+,d0-d7/a0-a6
L_007E14:
	bset.b	#0x7,_vbl_refresh.w
L_007E1A:
	addq.w	#0x4,a4
	move.w	#0x8f04,(a0)
	move.w	0x12(a6),d0
	bpl.s	L_007E28
	moveq	#0x0,d0
L_007E28:
	move.l	(a4)+,d6
	move.w	#0x2222,d2
	cmp.w	(a5)+,d0
	beq.s	L_007E4E
	blt.s	L_007E42
	move.w	#0x1111,d2
	move.w	d0,-0x2(a5)
	bsr.w	panel_bar
	bra.s	L_007E4E
L_007E42:
	neg.w	d0
	move.w	d0,-0x2(a5)
	neg.w	d0
	bsr.w	panel_bar
L_007E4E:
	move.l	(a4)+,d6
	moveq	#0x0,d4
	moveq	#0x0,d0
	moveq	#0x0,d1
	tst.w	0x12(a6)
	bmi.s	L_007EC2
	move.w	0x40(a6),d4
	bne.s	L_007E6A
	move.w	(a3),d4
	bne.s	L_007E6A
	move.w	0x36(a6),d4
L_007E6A:
	move.w	d4,(a3)
	beq.s	L_007EC2
	lea	_objects.l,a2
	move.l	a2,d2
	adda.w	d4,a2
	add.w	0x1e(a2),d2
	cmp.l	a6,d2
	bne.s	L_007E9C
	move.b	0x17(a2),d0
	add.w	d0,d0
	lea	_max_ammo,a3
	move.w	0(a3,d0.w),d2
	bgt.s	L_007EA0
	tst.w	0x12(a2)
	bmi.s	L_007EB4
	moveq	#0x10,d1
	bra.s	L_007EB4
L_007E9C:
	moveq	#0x0,d4
	bra.s	L_007E6A
L_007EA0:
	move.w	0x12(a2),d1
	bpl.s	L_007EAA
	moveq	#0x0,d1
	bra.s	L_007EB4
L_007EAA:
	addq.w	#0x1,d1
	addq.w	#0x1,d2
	lsl.w	#0x4,d1
	divu.w	d2,d1
	addq.w	#0x1,d1
L_007EB4:
	move.b	0x19(a2),d0
	lsr.b	#0x1,d0
	cmp.w	0x40(a6),d4
	bne.s	L_007EC2
	neg.w	d4
L_007EC2:
	cmp.w	(a5)+,d4
	beq.w	L_007F64
	cmpi.w	#0x14,d0
	bcs.s	L_007ED0
	subq.w	#0x2,d0
L_007ED0:
	move.w	d4,-0x2(a5)
	move.w	d1,-(a7)
	lea	0x1d0550.l,a1
	mulu.w	#0x90,d0
	adda.w	d0,a1
	move.l	d7,d1
	swap	d1
	add.l	d6,d1
	move.w	#0x60,d0
	moveq	#0x20,d2
	bsr.w	dma_queue_add
	adda.w	d0,a1
	add.w	d0,d1
	bsr.w	dma_queue_add
	adda.w	d0,a1
	add.w	d0,d1
	bsr.w	dma_queue_add
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.l	(a4),d6
	add.l	d7,d6
	move.l	d6,(a0)
	moveq	#0x7,d5
	tst.w	0x12(a6)
	bmi.s	L_007F5A
	lea	_objects.l,a2
	move.l	#0x33333333,d1
	move.l	#0x66666666,d2
	tst.w	d4
	bpl.s	L_007F3E
	neg.w	d4
	move.l	#0x22222222,d1
	move.l	#0xcccccccc,d2
L_007F3E:
	move.w	0x36(a6),d0
	beq.s	L_007F5A
L_007F44:
	cmp.w	d0,d4
	bne.s	L_007F4C
	move.l	d1,(a1)
	bra.s	L_007F4E
L_007F4C:
	move.l	d2,(a1)
L_007F4E:
	move.w	0x1a(a2,d0.w),d0
	dbeq	d5,L_007F44
	subq.w	#0x1,d5
	blt.s	L_007F62
L_007F5A:
	moveq	#-1,d0
L_007F5C:
	move.l	d0,(a1)
	dbra	d5,L_007F5C
L_007F62:
	move.w	(a7)+,d1
L_007F64:
	addq.w	#0x4,a4
	move.l	(a4)+,d6
	move.w	d1,d0
	cmp.w	(a5)+,d0
	beq.s	L_007F7A
	move.w	#0x2222,d2
	move.w	d0,-0x2(a5)
	bsr.w	panel_bar
L_007F7A:
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_007FA2
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_007F9E
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_007F9E:
	movem.l	(a7)+,d0-d7/a0-a6
L_007FA2:
	bset.b	#0x7,_vbl_refresh.w
	move.w	#0x8f04,(a0)
	tst.w	0x12(a6)
	bpl.s	L_007FCA
	moveq	#0x2,d2
	moveq	#-1,d0
L_007FB6:
	move.l	(a4)+,d6
	add.l	d7,d6
	move.l	d6,(a0)
	moveq	#0x7,d1
L_007FBE:
	move.l	d0,(a1)
	dbra	d1,L_007FBE
	dbra	d2,L_007FB6
	bra.s	L_007FF4
L_007FCA:
	lea	0x43(a6),a3
	move.l	#0xcccc2222,d5
	bsr.w	panel_drug_bar
	lea	0x4b(a6),a3
	move.l	#0xdddd3333,d5
	bsr.w	panel_drug_bar
	lea	0x47(a6),a3
	move.l	#0x88884444,d5
	bsr.w	panel_drug_bar
L_007FF4:
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_00801C
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_008018
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_008018:
	movem.l	(a7)+,d0-d7/a0-a6
L_00801C:
	lea	_pad_new.w,a6
	lea	_team_rec.l,a4
	movea.l	_focus_obj.w,a0
	tst.b	_two_players.w
	beq.s	L_008046
	tst.w	0x12(a0)
	bmi.s	L_008038
	bsr.s	panel_arrow
L_008038:
	lea	_pad2_new.w,a6
	lea	_team_rec+0x35c.l,a4
	movea.l	_focus_obj2.w,a0
L_008046:
	tst.w	0x12(a0)
	bmi.s	L_00804E
	bsr.s	panel_arrow
L_00804E:
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; panel_arrow (008054): Selection arrow (piece 0x6B0) above the panel of the agent picked on pad a6
; (team record a4), while choosing.
panel_arrow:
	tst.b	0x13(a6)
	bne.s	L_00809E
	moveq	#0x0,d1
	move.b	(a4)+,d1
	add.b	(a4),d1
	moveq	#0x24,d0
	tst.b	0x12(a6)
	bne.s	L_008078
	tst.b	0x11(a6)
	beq.s	L_00809E
	move.w	0x295e(a6),d0
	add.w	d0,d0
	addi.w	#0x32,d0
L_008078:
	add.b	d1,d1
	add.w	panel_arrow_x(pc,d1.w),d0
	mulu.w	#0x2c,d1
	lea	_agents.l,a3
	adda.w	d1,a3
	move.w	#0xa7,d1
	move.w	#0x95bc,d2
	lea	0x6b0.w,a0
	tst.w	0x12(a6)
	bpl.w	queue_sprite
L_00809E:
	rts
; panel_arrow_x (0080A0): Arrow x per agent.
panel_arrow_x:
	.byte	0xff,0xf8,0x00,0x40,0x00,0xa8,0x00,0xf0
; panel_bar (0080A8): Write a 16-step bar at VDP command d6 + d7: d0 steps of pattern d2, the rest
; colour 15.
panel_bar:
	add.l	d7,d6
	move.l	d6,(a0)
	moveq	#0x10,d1
	sub.w	d0,d1
	bcc.s	L_0080B6
	moveq	#0x10,d0
	moveq	#0x0,d1
L_0080B6:
	moveq	#-1,d3
	bra.s	L_0080BC
L_0080BA:
	move.w	d3,(a1)
L_0080BC:
	dbra	d1,L_0080BA
	bra.s	L_0080C4
L_0080C2:
	move.w	d2,(a1)
L_0080C4:
	dbra	d0,L_0080C2
	rts
; panel_drug_bar (0080CA): Draw the bar of struct drug a3 at the next VRAM address of a4 in the colours
; d5: 16 columns spanning lag and level, with a marker at base.
panel_drug_bar:
	move.l	(a4)+,d6
	add.l	d7,d6
	move.l	d6,(a0)
	move.w	#0xff,d0
	move.w	d0,d1
	move.w	d0,d2
	sub.b	(a3),d0
	sub.b	0x2(a3),d1
	sub.b	0x1(a3),d2
	lsr.w	#0x4,d0
	lsr.w	#0x4,d1
	lsr.w	#0x4,d2
	suba.w	#0x20,a7
	lea	(a7),a2
	moveq	#-1,d3
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	move.l	d3,(a2)+
	cmp.b	d1,d0
	bcc.s	L_008108
	exg.l	d0,d1
	swap	d5
L_008108:
	cmp.w	d0,d2
	bcc.s	L_00811E
	cmp.w	d1,d2
	bls.s	L_00812E
	lea	0(a7,d1.w),a2
	adda.w	d1,a2
	move.w	d2,d3
	sub.w	d1,d3
	sub.w	d2,d0
	bra.s	L_00813E
L_00811E:
	lea	0(a7,d1.w),a2
	adda.w	d1,a2
	move.w	d0,d3
	sub.w	d1,d3
	neg.w	d0
	add.w	d2,d0
	bra.s	L_00813E
L_00812E:
	lea	0(a7,d2.w),a2
	adda.w	d2,a2
	move.w	d1,d3
	sub.w	d2,d3
	sub.w	d1,d0
	bra.s	L_00813E
L_00813C:
	move.w	d5,(a2)+
L_00813E:
	dbra	d3,L_00813C
	swap	d5
L_008144:
	move.w	d5,(a2)+
	dbra	d0,L_008144
	add.w	d2,d2
	move.w	#0x1111,0(a7,d2.w)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	move.l	(a7)+,(a1)
	rts
; _UpdateScanner (008164): C: UpdateScanner(x, y): the scanner around map cell x, y in _scanner_buf (a
; 4-bit bitmap), in two calls: first the map shapes (colours by shape from ROM 0x866A), then the objects
; as dots (the highest priority per cell: player and leaders 0x1C, enemy agents 0x18, enforcers 0x14,
; guards 0x10, vehicles 0xC, civilians 8, effects 4; an enemy agent seen sets _combat_music), the cross
; lines and the pointer to _objective_pos (_hud_pointer). Continues in hit.s.
_UpdateScanner:
	movem.l	d3-d7/a2-a6,-(a7)
	tst.b	_scanner_busy.w
	bne.w	L_008256
	movem.w	0x2c(a7),d6-d7
	movem.w	d6-d7,_scanner_x.w
	subi.w	#0x10,d6
	subi.w	#0xc,d7
	moveq	#0x0,d0
	moveq	#0x0,d1
	cmpi.w	#0x40,d6
	bls.s	L_0081A0
	bgt.s	L_008196
	move.w	d6,d0
	moveq	#0x0,d6
	bra.s	L_00819E
L_008196:
	move.w	#0x40,d0
	sub.w	d0,d6
	exg.l	d0,d6
L_00819E:
	neg.w	d0
L_0081A0:
	cmpi.w	#0x48,d7
	bls.s	L_0081B8
	bgt.s	L_0081AE
	move.w	d7,d1
	moveq	#0x0,d7
	bra.s	L_0081B6
L_0081AE:
	move.w	#0x48,d1
	sub.w	d1,d7
	exg.l	d1,d7
L_0081B6:
	neg.w	d1
L_0081B8:
	movem.w	d0-d1,_scanner_dx.w
	st.b	_scanner_busy.w
	lea	_scanner_buf.w,a6
	movea.l	_tile_map.w,a5
	lea	scanner_shape_colours,a2
	add.w	d7,d7
	moveq	#0x0,d3
	moveq	#0x60,d1
	move.w	#0xc0,d2
	moveq	#0x17,d5
L_0081DC:
	cmp.w	d2,d7
	bcs.s	L_0081FE
	moveq	#-1,d0
	move.l	d0,(a6)+
	adda.w	#0x5c,a6
	move.l	d0,(a6)+
	adda.w	#0x5c,a6
	move.l	d0,(a6)+
	adda.w	#0x5c,a6
	move.l	d0,(a6)+
	adda.w	#0x5c,a6
	bra.w	L_008248
L_0081FE:
	movea.l	a5,a0
	adda.w	0(a5,d7.w),a0
	moveq	#0xf,d4
L_008206:
	cmp.w	d1,d6
	bcc.s	L_008214
	move.b	0(a0,d6.w),d3
	move.b	0(a2,d3.w),(a6)
	bra.s	L_008216
L_008214:
	st.b	(a6)
L_008216:
	addq.w	#0x1,d6
	cmp.w	d1,d6
	bcc.s	L_008232
	move.b	0(a0,d6.w),d3
	move.b	0x2a(a2,d3.w),d0
	and.b	d0,(a6)+
	moveq	#0x3,d3
	and.w	d4,d3
	bne.s	L_00823E
	adda.w	#0x5c,a6
	bra.s	L_00823E
L_008232:
	addq.w	#0x1,a6
	moveq	#0x3,d3
	and.w	d4,d3
	bne.s	L_00823E
	adda.w	#0x5c,a6
L_00823E:
	addq.w	#0x1,d6
	dbra	d4,L_008206
	subi.w	#0x20,d6
L_008248:
	addq.w	#0x2,d7
	suba.w	#0x17c,a6
	dbra	d5,L_0081DC
	bra.w	L_008658
L_008256:
	movem.w	_scanner_x.w,d6-d7
	subi.w	#0xf,d6
	subi.w	#0xb,d7
	add.w	_scanner_dx.w,d6
	add.w	_scanner_dy.w,d7
	lea	_scanner_buf.w,a6
	lea	_grid.l,a4
	moveq	#0x60,d0
	muls.w	d7,d0
	add.w	d6,d0
	add.w	d0,d0
	adda.w	d0,a4
	move.w	#0x60,d2
	lea	_objects.l,a3
	move.l	_focus_obj.w,d0
	sub.w	a3,d0
	move.w	d0,-(a7)
	moveq	#0x15,d5
L_008294:
	cmp.w	d2,d7
	bcs.s	L_0082A8
	addq.w	#0x1,d7
	adda.w	#0xc0,a4
	addq.w	#0x4,a6
	dbra	d5,L_008294
	bra.w	scanner_overlay
L_0082A8:
	lea	0x1(a6),a5
	moveq	#0xe,d4
L_0082AE:
	cmp.w	d2,d6
	bcc.s	L_0082C4
	move.w	(a4),d1
	beq.s	L_0082C4
	moveq	#0x0,d3
	moveq	#0x0,d0
L_0082BA:
	move.b	0x16(a3,d1.w),d0
	add.b	d0,d0
	jmp	scanner_kind_table(pc,d0.w)
L_0082C4:
	bra.w	L_008398
; scanner_kind_table (0082C8): Dot by object kind (first column of the pair).
scanner_kind_table:
	bra.s	L_0082C4
	bra.s	L_008312
	bra.s	L_0082F2
	bra.s	L_0082D2
	bra.s	L_008308
L_0082D2:
	bra.s	L_008342
; scanner_dot_prio (0082D4): Dot priority by faction - 4 (enemy agent, player agent, enforcers, guards,
; civilians).
scanner_dot_prio:
	.byte	0x18,0x00,0x00,0x00,0x1c,0x00,0x00,0x00,0x14,0x00,0x00,0x00,0x14,0x00,0x00,0x00
	.byte	0x10,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x08,0x00
L_0082F2:
	tst.w	0x12(a3,d1.w)
	bmi.s	L_008342
	tst.w	0x26(a3,d1.w)
	bne.s	L_008342
	cmpi.b	#0xc,d3
	bcc.s	L_008342
	moveq	#0xc,d3
	bra.s	L_008342
L_008308:
	cmpi.b	#0x4,d3
	bcc.s	L_008342
	moveq	#0x4,d3
	bra.s	L_008342
L_008312:
	tst.w	0x12(a3,d1.w)
	bmi.s	L_008342
	tst.w	0x24(a3,d1.w)
	bne.s	L_008342
	tst.w	0x20(a3,d1.w)
	beq.s	L_008328
	moveq	#0x1c,d0
	bra.s	L_00833C
L_008328:
	cmp.w	(a7),d1
	beq.s	L_0082C4
	move.b	0x19(a3,d1.w),d0
	subq.w	#0x4,d0
	bne.s	L_008338
	st.b	_combat_music.w
L_008338:
	move.b	scanner_dot_prio(pc,d0.w),d0
L_00833C:
	cmp.b	d0,d3
	bcc.s	L_008342
	move.b	d0,d3
L_008342:
	move.w	0(a3,d1.w),d1
	bne.w	L_0082BA
	subq.b	#0x8,d3
	bhi.s	L_008384
	beq.s	L_008376
	addq.b	#0x4,d3
	bne.s	L_008398
	andi.b	#0xf0,0x4(a6)
	ori.b	#0x2,0x4(a6)
	bra.s	L_008398
; scanner_dot_colours (008362): Dot colour pairs (left nibble) by priority.
scanner_dot_colours:
	.byte	0x11,0x00,0x11,0x00,0x33,0x00,0xdd,0x00,0x44,0x00,0x66,0x00,0x22,0x00,0xcc,0x00
	.byte	0xee,0x00,0x11,0x00
L_008376:
	andi.b	#0xf0,0x4(a6)
	ori.b	#0x1,0x4(a6)
	bra.s	L_008398
L_008384:
	btst.b	#0x4,_anim_ticks+1.w
	beq.s	L_00838E
	addq.w	#0x2,d3
L_00838E:
	.word	0x103b,0x30ce	; move.b $835e(pc, d3.w), d0
	move.b	d0,(a6)
	move.b	d0,0x4(a6)
L_008398:
	addq.w	#0x2,a4
	addq.w	#0x1,d6
	cmp.w	d2,d6
	bcc.s	L_0083B2
	move.w	(a4),d1
	beq.s	L_0083B2
	moveq	#0x0,d3
	moveq	#0x0,d0
L_0083A8:
	move.b	0x16(a3,d1.w),d0
	add.b	d0,d0
	jmp	scanner_kind_table2(pc,d0.w)
L_0083B2:
	bra.w	L_0084A0
; scanner_kind_table2 (0083B6): Dot by object kind (second column of the pair).
scanner_kind_table2:
	bra.s	L_0083B2
	bra.s	L_008400
	bra.s	L_0083E0
	bra.s	L_0083C0
	bra.s	L_0083F6
L_0083C0:
	bra.s	L_008430
; scanner_dot_prio2 (0083C2): The same as scanner_dot_prio.
scanner_dot_prio2:
	.byte	0x18,0x00,0x00,0x00,0x1c,0x00,0x00,0x00,0x14,0x00,0x00,0x00,0x14,0x00,0x00,0x00
	.byte	0x10,0x00,0x00,0x00,0x10,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x08,0x00
L_0083E0:
	tst.w	0x12(a3,d1.w)
	bmi.s	L_008430
	tst.w	0x26(a3,d1.w)
	bne.s	L_008430
	cmpi.b	#0xc,d3
	bcc.s	L_008430
	moveq	#0xc,d3
	bra.s	L_008430
L_0083F6:
	cmpi.b	#0x4,d3
	bcc.s	L_008430
	moveq	#0x4,d3
	bra.s	L_008430
L_008400:
	tst.w	0x12(a3,d1.w)
	bmi.s	L_008430
	tst.w	0x24(a3,d1.w)
	bne.s	L_008430
	tst.w	0x20(a3,d1.w)
	beq.s	L_008416
	moveq	#0x1c,d0
	bra.s	L_00842A
L_008416:
	cmp.w	(a7),d1
	beq.s	L_0083B2
	move.b	0x19(a3,d1.w),d0
	subq.w	#0x4,d0
	bne.s	L_008426
	st.b	_combat_music.w
L_008426:
	move.b	scanner_dot_prio2(pc,d0.w),d0
L_00842A:
	cmp.b	d0,d3
	bcc.s	L_008430
	move.b	d0,d3
L_008430:
	move.w	0(a3,d1.w),d1
	bne.w	L_0083A8
	subq.b	#0x8,d3
	bhi.s	L_008472
	beq.s	scanner_mark_cell
	addq.b	#0x4,d3
	bne.s	L_0084A0
	andi.b	#0xf,0x4(a5)
	ori.b	#0x20,0x4(a5)
	bra.s	L_0084A0
	.byte	0x01,0x10,0x01,0x10,0x03,0x30,0x0d,0xd0,0x04,0x40,0x06,0x60,0x02,0x20,0x0c,0xc0
	.byte	0x0e,0xe0,0x01,0x10
