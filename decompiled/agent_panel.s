	.include	"hw.inc"
	.text
	.globl	_DrawSelAgentFrame
	.globl	_ClearAgentPanel
	.globl	_DrawBrainMod
	.globl	_DrawEyesMod
	.globl	_DrawHeartMod
	.globl	_DrawChestMod
	.globl	_DrawArmsMod
	.globl	_DrawLegsMod
	.globl	_DrawPanelWeapon
	.globl	_UploadBodyGfx
	.globl	_ClearModDisplay
	.globl	_ShowBrainMod
	.globl	_ShowEyesMod
	.globl	_ShowHeartMod
	.globl	_ShowChestMod
	.globl	_ShowArmsMod
	.globl	_ShowLegsMod
	.globl	body_gfx
	.globl	_UploadPortraitGfx
	.globl	_DrawPortrait
	.globl	portrait_part
	.globl	_DrawWeaponSlot
	.globl	empty_slot
	.globl	_DrawWeaponIcon
	.globl	_UploadWeaponIcon
	.globl	_DrawButtonIcon
	.globl	_PassDrawCursor
	.globl	_ScrollText
; _DrawSelAgentFrame (00B1DC): C: DrawSelAgentFrame(): on alternate ticks, write the frame of the
; selected agent's panel (9 columns of 3 cells, tiles from 0x56 by agent) into the plane at VRAM 0xEB00
; + the panel's x (ROM 0x2B77C by agent).
_DrawSelAgentFrame:
	btst.b	#0x0,_clock+2.w
	bne.s	L_00B240
	movem.l	d3-d7/a2-a6,-(a7)
	moveq	#0x0,d0
	move.w	_sel_agent.l,d0
	add.w	d0,d0
	lea	0x2b77c.l,a0
	move.w	0(a0,d0.w),d0
	lsr.w	#0x2,d0
	swap	d0
	move.w	_sel_agent.l,d2
	ror.w	#0x3,d2
	addi.w	#0x56,d2
	move.l	#0x6b000003,d1
	add.l	d0,d1
	lea	0xc00004.l,a0
	lea	-0x4(a0),a1
	move.w	#0x8f80,(a0)
	moveq	#0x8,d0
L_00B224:
	move.l	d1,(a0)
	move.w	d2,(a1)
	addq.w	#0x1,d2
	move.w	d2,(a1)
	addq.w	#0x1,d2
	move.w	d2,(a1)
	addq.w	#0x1,d2
	addi.l	#0x20000,d1
	dbra	d0,L_00B224
	movem.l	(a7)+,d3-d7/a2-a6
L_00B240:
	rts
; mod_cell (00B242): Mod icon as a plane cell: _tile_buf at cell x d0, row d1 + 22 of the agent's panel
; (arg 1), tile d2 plus the level's offset (ROM 0x2B784 by level, arg 2), high priority.
mod_cell:
	lea	_tile_buf.l,a0
	addi.w	#0x16,d1
	mulu.w	#0x28,d1
	add.w	d0,d1
	add.w	d1,d1
	adda.w	d1,a0
	lea	0x2b77c.l,a1
	move.w	0x4(a7),d0
	add.w	d0,d0
	move.w	0(a1,d0.w),d0
	lsr.w	#0x2,d0
	adda.w	d0,a0
	lea	0x2b784.l,a1
	move.w	0x6(a7),d0
	add.w	d0,d0
	add.w	-0x2(a1,d0.w),d2
	addi.w	#0x8000,d2
	move.w	d2,(a0)
	rts
; mod_sprite (00B282): Mod icon as a sprite (piece a0) at x d0 + the agent's panel x, y d1 + 0xB0, tile
; d2 plus the level's offset.
mod_sprite:
	move.w	d0,-(a7)
	addi.w	#0xb0,d1
	lea	0x2b784.l,a1
	move.w	0x8(a7),d0
	add.w	d0,d0
	add.w	-0x2(a1,d0.w),d2
	lea	0x2b77c.l,a1
	move.w	0x6(a7),d0
	add.w	d0,d0
	move.w	0(a1,d0.w),d0
	add.w	(a7)+,d0
	bra.w	queue_sprite
; _ClearAgentPanel (00B2AE): C: ClearAgentPanel(agent): the empty-panel sprites of an agent (pieces
; 0x6C0 and 0x6A0-0x694).
_ClearAgentPanel:
	moveq	#0x28,d0
	move.w	#0xb4,d1
	lea	0x2b77c.l,a1
	move.w	0x4(a7),d2
	add.w	d2,d2
	add.w	0(a1,d2.w),d0
	move.w	#0x71,d2
	lea	0x6c0.w,a0
	bsr.w	queue_sprite
	addi.w	#0xffe0,d0
	move.w	#0x77,d2
	lea	0x6a0.w,a0
	bsr.w	queue_sprite_hw
	addq.w	#0x8,d0
	subq.w	#0x4,a0
	bsr.w	queue_sprite_hw
	addq.w	#0x8,d0
	subq.w	#0x4,a0
	bsr.w	queue_sprite_hw
	addq.w	#0x8,d0
	subq.w	#0x4,a0
	bra.w	queue_sprite_hw
; _DrawBrainMod (00B2F8): C: DrawBrainMod(agent, level): mod_cell tile 0x7C at 6, 0.
_DrawBrainMod:
	move.w	#0x7c,d2
	moveq	#0x6,d0
	moveq	#0x0,d1
	bra.w	mod_cell
; _DrawEyesMod (00B304): C: DrawEyesMod(agent, level): mod_cell tile 0x7D at 6, 1.
_DrawEyesMod:
	move.w	#0x7d,d2
	moveq	#0x6,d0
	moveq	#0x1,d1
	bra.w	mod_cell
; _DrawHeartMod (00B310): C: DrawHeartMod(agent, level): mod_sprite tile 0x7E.
_DrawHeartMod:
	move.w	#0x7e,d2
	moveq	#0x34,d0
	moveq	#0x5,d1
	lea	0x69c.w,a0
	bra.w	mod_sprite
; _DrawChestMod (00B320): C: DrawChestMod(agent, level): mod_sprite tile 0x7F.
_DrawChestMod:
	move.w	#0x7f,d2
	moveq	#0x34,d0
	moveq	#0x5,d1
	lea	0x69c.w,a0
	bra.w	mod_sprite
; _DrawArmsMod (00B330): C: DrawArmsMod(agent, level): mod_sprite tile 0x80.
_DrawArmsMod:
	move.w	#0x80,d2
	moveq	#0x2e,d0
	moveq	#0x5,d1
	lea	0x6ac.w,a0
	bra.w	mod_sprite
; _DrawLegsMod (00B340): C: DrawLegsMod(agent, level): mod_sprite tile 0x82.
_DrawLegsMod:
	move.w	#0x82,d2
	moveq	#0x2e,d0
	moveq	#0xd,d1
	lea	0x6ac.w,a0
	bra.w	mod_sprite
; _DrawPanelWeapon (00B350): C: DrawPanelWeapon(agent, slot, type): weapon icon (ROM 0x2B78A by
; item_sprite_kind) in the agent's panel: slots 0-3 as two cells in _tile_buf, the others as sprites
; below.
_DrawPanelWeapon:
	move.w	0x8(a7),d2
	ble.w	L_00B3D2
	lea	item_sprite_kind(pc),a0
	move.b	-0x1(a0,d2.w),d2
	add.w	d2,d2
	lea	0x2b78a.l,a0
	move.w	0(a0,d2.w),d2
	cmpi.w	#0x4,0x6(a7)
	bcc.s	L_00B3A6
	lea	_tile_buf+0x6e0.l,a0
	lea	0x2b77c.l,a1
	move.w	0x4(a7),d0
	add.w	d0,d0
	move.w	0(a1,d0.w),d0
	lsr.w	#0x2,d0
	move.w	0x6(a7),d1
	addq.w	#0x1,d1
	add.w	d1,d1
	add.w	d0,d1
	adda.w	d1,a0
	addi.w	#0x8079,d2
	move.w	d2,(a0)
	addq.w	#0x1,d2
	move.w	d2,0x50(a0)
	rts
L_00B3A6:
	lea	0x2b77c.l,a1
	move.w	0x4(a7),d0
	add.w	d0,d0
	move.w	0(a1,d0.w),d0
	moveq	#0x3,d1
	and.w	0x6(a7),d1
	lsl.w	#0x3,d1
	addq.w	#0x8,d1
	add.w	d1,d0
	move.w	#0xbd,d1
	lea	0x69c.w,a0
	addi.w	#0x7b,d2
	bra.w	queue_sprite
L_00B3D2:
	rts
; _UploadBodyGfx (00B3D4): C: UploadBodyGfx(): when _body_wanted changed, unpack the body figure tiles
; (ROM 0x1DC81C male, 0x1DDD6C female) at _panel_attr.
_UploadBodyGfx:
	move.w	_body_wanted.l,d0
	bmi.s	L_00B412
	cmp.w	_body_shown.l,d0
	beq.s	L_00B412
	move.w	d0,_body_shown.l
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1dc81c.l,a1
	tst.w	d0
	beq.s	L_00B3FE
	lea	0x1ddd6c.l,a1
L_00B3FE:
	adda.w	(a1),a1
	move.w	#0x7ff,d0
	and.w	_panel_attr.l,d0
	bsr.w	unpack_tiles_at
	movem.l	(a7)+,d3-d7/a2-a6
L_00B412:
	rts
; _ClearModDisplay (00B414): C: ClearModDisplay(): the bare body figure as sprites at 0xCA, 0xB0.
_ClearModDisplay:
	bsr.w	body_gfx
	adda.w	0x2(a0),a0
	move.w	#0xb0,-(a7)
	move.w	#0xca,-(a7)
L_00B424:
	movem.w	(a7),d0-d1
	add.w	(a0)+,d0
	bmi.s	L_00B43A
	add.w	(a0)+,d1
	move.w	_panel_attr.l,d2
	bsr.w	queue_sprite_hw
	bra.s	L_00B424
L_00B43A:
	addq.w	#0x4,a7
	rts
; _ShowBrainMod (00B43E): C: ShowBrainMod(level): brain mod sprite on the figure (level 3 on palette
; line 2).
_ShowBrainMod:
	move.w	0x4(a7),d2
	add.w	d2,d2
	add.w	d2,d2
	addi.w	#0x668e,d2
	moveq	#0x49,d0
	moveq	#0x2a,d1
	cmpi.w	#0x3,0x4(a7)
	bne.s	L_00B45A
	subi.w	#0x2000,d2
L_00B45A:
	lea	0x6b0.w,a0
	bra.w	queue_sprite
; _ShowEyesMod (00B462): C: ShowEyesMod(level): eyes mod sprite.
_ShowEyesMod:
	move.w	0x4(a7),d2
	add.w	d2,d2
	add.w	d2,d2
	addi.w	#0x669a,d2
	moveq	#0x49,d0
	moveq	#0x2e,d1
	cmpi.w	#0x3,0x4(a7)
	bne.s	L_00B47E
	subi.w	#0x2000,d2
L_00B47E:
	lea	0x6b0.w,a0
	bra.w	queue_sprite
; _ShowHeartMod (00B486): C: ShowHeartMod(level): heart mod sprite.
_ShowHeartMod:
	move.w	0x4(a7),d2
	add.w	d2,d2
	add.w	d2,d2
	addi.w	#0x66a6,d2
	moveq	#0x4a,d0
	moveq	#0x43,d1
	lea	0x6b0.w,a0
	cmpi.w	#0x3,0x4(a7)
	bne.s	L_00B4A6
	subi.w	#0x2000,d2
L_00B4A6:
	bra.w	queue_sprite
; _ShowChestMod (00B4AA): C: ShowChestMod(level): chest mod pieces from the body figure's tables.
_ShowChestMod:
	moveq	#0x8,d0
	bra.s	show_body_mod
; _ShowArmsMod (00B4AE): C: ShowArmsMod(level): arms mod pieces.
_ShowArmsMod:
	moveq	#0x4,d0
	bra.s	show_body_mod
; _ShowLegsMod (00B4B2): C: ShowLegsMod(level): legs mod pieces.
_ShowLegsMod:
	moveq	#0xc,d0
; show_body_mod (00B4B4): Pieces of body part d0 (table offset) for the level (arg) on the figure.
show_body_mod:
	bsr.w	body_gfx
	move.w	0(a0,d0.w),d1
	adda.w	0x2(a0,d0.w),a0
	move.w	0x4(a7),d2
	subq.w	#0x1,d2
	mulu.w	(a0)+,d2
	move.w	d2,-(a7)
	addi.w	#0xb0,d1
	move.w	d1,-(a7)
	move.w	#0xca,-(a7)
L_00B4D4:
	movem.w	(a7),d0-d2
	add.w	(a0)+,d0
	bmi.s	L_00B4F6
	add.w	(a0)+,d1
	add.w	_panel_attr.l,d2
	cmpi.w	#0x3,0xa(a7)
	bne.s	L_00B4F0
	subi.w	#0x2000,d2
L_00B4F0:
	bsr.w	queue_sprite_hw
	bra.s	L_00B4D4
L_00B4F6:
	addq.w	#0x6,a7
	rts
; body_gfx (00B4FA): a0 = the body figure data shown (male, or female when _body_shown > 0).
body_gfx:
	lea	0x1dc81c.l,a0
	tst.w	_body_shown.l
	ble.s	L_00B50E
	lea	0x1ddd6c.l,a0
L_00B50E:
	rts
; _UploadPortraitGfx (00B510): C: UploadPortraitGfx(): when _portrait_wanted changed, unpack the
; portrait set (ROM 0x1DEF60, male or female) at tile 0x790.
_UploadPortraitGfx:
	move.w	_portrait_wanted.l,d0
	bmi.s	L_00B546
	cmp.w	_portrait_shown.l,d0
	beq.s	L_00B546
	move.w	d0,_portrait_shown.l
	sne.b	d0
	andi.w	#0x2,d0
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1def60.l,a1
	adda.w	0x2(a1,d0.w),a1
	move.w	#0x790,d0
	bsr.w	unpack_tiles_at
	movem.l	(a7)+,d3-d7/a2-a6
L_00B546:
	rts
; _DrawPortrait (00B548): C: DrawPortrait(female, dim, colour, mods): build the face from parts chosen
; by the mod bits (eyes, brain, chest, heart, arms, legs) once the right set is loaded.
_DrawPortrait:
	tst.w	0x4(a7)
	sne.b	d0
	andi.w	#0x1,d0
	move.w	d0,_portrait_wanted.l
	cmp.w	_portrait_shown.l,d0
	beq.s	L_00B562
	rts
L_00B562:
	move.w	0x8(a7),d1
	bpl.s	L_00B56A
	moveq	#0x3,d1
L_00B56A:
	ror.w	#0x3,d1
	moveq	#0x0,d0
	tst.w	0x6(a7)
	bpl.s	L_00B578
	move.w	#0x6000,d0
L_00B578:
	movem.l	d3-d7/a2-a6,-(a7)
	movem.w	d0-d1,-(a7)
	tst.w	0x30(a7)
	sne.b	d6
	andi.w	#0x2,d6
	move.w	0x32(a7),d5
	moveq	#0x0,d0
	bsr.w	portrait_part
	moveq	#0x4,d0
	btst	#0x1,d5
	beq.s	L_00B5A6
	btst	#0x0,d5
	beq.s	L_00B5A4
	addq.w	#0x4,d0
L_00B5A4:
	bsr.s	portrait_part
L_00B5A6:
	moveq	#0xc,d0
	btst	#0x2,d5
	beq.s	L_00B5B0
	addq.w	#0x4,d0
L_00B5B0:
	bsr.s	portrait_part
	moveq	#0x14,d0
	btst	#0x3,d5
	bne.s	L_00B5C2
	btst	#0x4,d5
	bne.s	L_00B5C2
	addq.w	#0x4,d0
L_00B5C2:
	bsr.s	portrait_part
	moveq	#0x1c,d0
	move.w	#0x60,d1
	and.w	d5,d1
	lsr.w	#0x3,d1
	add.w	d1,d0
	bsr.s	portrait_part
	moveq	#0x2c,d0
	bsr.s	portrait_part
	moveq	#0x30,d0
	btst	#0x9,d5
	bne.s	L_00B5EA
	move.w	#0x180,d1
	and.w	d5,d1
	lsr.w	#0x5,d1
	add.w	d1,d0
	bsr.s	portrait_part
L_00B5EA:
	move.w	#0x50,d0
	move.w	#0x7000,d1
	and.w	d5,d1
	bne.s	L_00B600
	btst	#0x1,d5
	beq.s	L_00B5FE
	addq.w	#0x4,d0
L_00B5FE:
	bsr.s	portrait_part
L_00B600:
	move.w	#0x40,d0
	move.w	#0xc00,d1
	and.w	d5,d1
	lsr.w	#0x8,d1
	add.w	d1,d0
	bsr.s	portrait_part
	addq.w	#0x4,a7
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; portrait_part (00B618): Sprites of portrait part d0 (+ d6 for the female set) at 0x185, 0xB9.
portrait_part:
	lea	0x1def60.l,a0
	add.w	d6,d0
	adda.w	0x6(a0,d0.w),a0
	move.w	(a0)+,d0
	bmi.s	L_00B646
	move.w	0x4(a7,d0.w),d3
	addi.w	#0x770,d3
	move.w	#0x185,d0
	move.w	#0xb9,d1
	add.w	(a0)+,d0
L_00B63A:
	add.w	(a0)+,d1
	move.w	d3,d2
	bsr.w	queue_sprite_hw
	add.w	(a0)+,d0
	bpl.s	L_00B63A
L_00B646:
	rts
; _DrawWeaponSlot (00B648): C: DrawWeaponSlot(slot, type): weapon icon sprite in one of 8 slots (slot_x,
; slot_y); type 0 or less: the empty icon.
_DrawWeaponSlot:
	move.w	0x6(a7),d2
	ble.w	empty_slot
	cmpi.w	#0x11,d2
	bne.s	L_00B65A
	moveq	#0xc,d2
	bra.s	L_00B66C
L_00B65A:
	cmpi.w	#0x14,d2
	bne.s	L_00B664
	moveq	#0xd,d2
	bra.s	L_00B66C
L_00B664:
	cmpi.w	#0xa,d2
	bls.s	L_00B66C
	subq.w	#0x1,d2
L_00B66C:
	move.w	d2,d0
	add.w	d2,d2
	add.w	d0,d2
	add.w	d2,d2
	addi.w	#0x7e,d2
	move.w	0x4(a7),d0
	add.w	d0,d0
	move.w	slot_y(pc,d0.w),d1
	move.w	slot_x(pc,d0.w),d0
	lea	0x6c0.w,a0
	bra.w	queue_sprite
; slot_x (00B68E): Weapon slot x.
slot_x:
	.byte	0x00,0x75,0x00,0x8a,0x00,0x9f,0x00,0xb4,0x00,0x75,0x00,0x8a,0x00,0x9f,0x00,0xb4
; slot_y (00B69E): Weapon slot y.
slot_y:
	.byte	0x00,0x7d,0x00,0x7d,0x00,0x7d,0x00,0x7d,0x00,0x8e,0x00,0x8e,0x00,0x8e,0x00,0x8e
; empty_slot (00B6AE): Empty slot icon.
empty_slot:
	move.w	0x4(a7),d0
	add.w	d0,d0
	move.w	slot_y(pc,d0.w),d1
	move.w	slot_x(pc,d0.w),d0
	move.w	#0x664,d2
	lea	0x6c0.w,a0
	bra.w	queue_sprite
; _DrawWeaponIcon (00B6C8): C: DrawWeaponIcon(type): once that icon is uploaded, map the 8 x 5 cells of
; the large weapon picture into _tile_buf.
_DrawWeaponIcon:
	move.w	0x4(a7),d0
	move.w	d0,_weapon_icon_wanted.l
	ble.s	L_00B734
	cmp.w	_weapon_icon_shown.l,d0
	bne.s	L_00B734
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1da7a2.l,a1
	add.w	d0,d0
	add.w	d0,d0
	move.w	-0x4(a1,d0.w),d2
	addi.w	#0x66a,d2
	move.w	#0x38,d0
	move.w	#0x280,d1
	lea	_tile_buf.l,a0
	adda.w	d0,a0
	adda.w	d1,a0
	moveq	#0x7,d3
	moveq	#0x50,d0
	move.w	#0x18e,d1
L_00B70C:
	move.w	d2,(a0)
	addq.w	#0x1,d2
	adda.w	d0,a0
	move.w	d2,(a0)
	addq.w	#0x1,d2
	adda.w	d0,a0
	move.w	d2,(a0)
	addq.w	#0x1,d2
	adda.w	d0,a0
	move.w	d2,(a0)
	addq.w	#0x1,d2
	adda.w	d0,a0
	move.w	d2,(a0)
	addq.w	#0x1,d2
	adda.w	d0,a0
	suba.w	d1,a0
	dbra	d3,L_00B70C
	movem.l	(a7)+,d3-d7/a2-a6
L_00B734:
	rts
; _UploadWeaponIcon (00B736): C: UploadWeaponIcon(): when _weapon_icon_wanted changed, unpack the large
; weapon picture (ROM 0x1DA7A2) at tile 0x66A.
_UploadWeaponIcon:
	move.w	_weapon_icon_wanted.l,d0
	ble.s	L_00B76A
	cmp.w	_weapon_icon_shown.l,d0
	beq.s	L_00B76A
	move.w	d0,_weapon_icon_shown.l
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1da7a2.l,a1
	add.w	d0,d0
	add.w	d0,d0
	adda.w	-0x2(a1,d0.w),a1
	move.w	#0x66a,d0
	bsr.w	unpack_tiles_at
	movem.l	(a7)+,d3-d7/a2-a6
L_00B76A:
	rts
; _DrawButtonIcon (00B76C): C: DrawButtonIcon(n): button prompt sprite (1 at x 0xCC, others at 0x129;
; negative = pressed).
_DrawButtonIcon:
	move.w	#0x91,d1
	move.w	0x4(a7),d2
	bpl.s	L_00B778
	neg.w	d2
L_00B778:
	cmpi.w	#0x1,d2
	bne.s	L_00B788
	move.w	#0xcc,d0
	move.w	#0x2026,d2
	bra.s	L_00B790
L_00B788:
	move.w	#0x129,d0
	move.w	#0x202f,d2
L_00B790:
	lea	0x6c4.w,a0
	tst.w	0x4(a7)
	bpl.w	queue_sprite
	move.w	#0x2002,d2
	bra.w	queue_sprite
; _PassDrawCursor (00B7A4): C: PassDrawCursor(x, y): cursor sprite at cell x, y.
_PassDrawCursor:
	movem.w	0x4(a7),d0-d1
	lsl.w	#0x3,d0
	lsl.w	#0x3,d1
	subq.w	#0x6,d0
	subi.w	#0x9,d1
	lea	0x6c4.w,a0
	move.w	#0xe002,d2
	bra.w	queue_sprite
; _ScrollText (00B7C0): C: ScrollText(text): scroll plane A up a line every 2 frames, printing the next
; text line centred every 16 lines (a leading 1 = large font, 0 = empty line), until a negative byte.
_ScrollText:
	movem.l	d3-d7/a2-a6,-(a7)
	clr.w	-(a7)
	move.w	#0xe00,_plane_a_attr.w
L_00B7CC:
	subq.w	#0x1,(a7)
	bgt.s	L_00B840
	lea	_tile_buf.l,a0
	moveq	#0x0,d0
	moveq	#0x27,d1
L_00B7DA:
	move.l	d0,(a0)+
	dbra	d1,L_00B7DA
	move.w	#0x10,(a7)
	movea.l	0x2e(a7),a0
	tst.b	(a0)
	bgt.s	L_00B7F0
	addq.w	#0x1,a0
	bra.s	L_00B81A
L_00B7F0:
	moveq	#0x8,d5
	moveq	#0x0,d6
	cmpi.b	#0x1,(a0)
	bne.s	L_00B800
	addq.w	#0x1,a0
	moveq	#0x18,d5
	moveq	#0x1,d6
L_00B800:
	bsr.w	strlen_a0
	lsl.w	d6,d0
	lsr.w	#0x1,d0
	neg.w	d0
	addi.w	#0x14,d0
	moveq	#0x0,d1
	bsr.w	text_at
	move.w	d5,d0
	bsr.w	print
L_00B81A:
	move.l	a0,0x2e(a7)
	moveq	#0x0,d0
	moveq	#0x1,d6
	bsr.w	upload_plane_rows
	move.w	#0x1fff,d1
	move.w	_plane_a_attr.w,d0
	addi.w	#0x100,d0
	and.w	d1,d0
	not.w	d1
	and.w	_plane_a_attr.w,d1
	or.w	d1,d0
	move.w	d0,_plane_a_attr.w
L_00B840:
	addq.w	#0x1,_vscroll_a.w
	andi.w	#0x1ff,_vscroll_a.w
	bsr.w	_WaitVBlankAll
	bsr.w	_WaitVBlankAll
	bsr.w	_RefreshVdp
	movea.l	0x2e(a7),a0
	tst.b	(a0)
	bpl.w	L_00B7CC
	addq.w	#0x2,a7
	movem.l	(a7)+,d3-d7/a2-a6
	rts
