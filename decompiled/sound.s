	.include	"hw.inc"
	.text
	.globl	_ClearSoundRequests
	.globl	_PlayQueuedSound
	.globl	_QueueSound
	.globl	queue_sound_prio
	.globl	_PlaySample
	.globl	_PlayMusic
	.globl	_StopMusic
	.globl	_ResumeSound
	.globl	_PauseSound
	.globl	_DrawObjects
	.globl	draw_objects_row
; _ClearSoundRequests (005B7C): C: ClearSoundRequests(): no sample requested this frame.
_ClearSoundRequests:
	st.b	_sound_req.w
	st.b	_sound_req_prio.w
	rts
; _PlayQueuedSound (005B86): C: PlayQueuedSound(): play the sample chosen this frame (sample table at
; ROM 0x1EF934).
_PlayQueuedSound:
	move.b	_sound_req.w,d1
	bmi.s	L_005BAE
	ext.w	d1
	movem.l	d3-d7/a2-a6,-(a7)
	move.w	d1,d0
	lea	0x1ef934.l,a0
	st.b	_snd_busy.w
	moveq	#0x0,d1
	jsr	sndjt_sample_play
	clr.b	_snd_busy.w
	movem.l	(a7)+,d3-d7/a2-a6
L_005BAE:
	rts
; _QueueSound (005BB0): C: QueueSound(obj, n): request sample n if obj is near the view and n outranks
; this frame's request (sound_prios).
_QueueSound:
	movea.l	0x4(a7),a0
	moveq	#0x1,d0
	add.b	0x4(a0),d0
	add.w	d0,d0
	sub.w	_view_cell_x.l,d0
	cmpi.w	#0x2c,d0
	bhi.s	L_005BF2
	moveq	#0x2,d0
	add.b	0x6(a0),d0
	add.w	d0,d0
	sub.w	_view_cell_y.l,d0
	cmpi.w	#0x34,d0
	bhi.s	L_005BF2
	move.w	0x8(a7),d1
; queue_sound_prio (005BE0): Request sample d1 if it outranks this frame's request.
queue_sound_prio:
	move.b	sound_prios(pc,d1.w),d0
	cmp.b	_sound_req_prio.w,d0
	ble.s	L_005BF2
	move.b	d1,_sound_req.w
	move.b	d0,_sound_req_prio.w
L_005BF2:
	rts
; sound_prios (005BF4): Priority of each of the 10 samples.
sound_prios:
	.byte	0x01,0x00,0x0b,0x04,0x08,0x05,0x09,0x03,0x02,0x0a
; _PlaySample (005BFE): C: PlaySample(n): play sample n now (unused; starts with a harmless btst d3,d6).
_PlaySample:
	btst	d3,d6
	movem.l	d3-d7/a2-a6,-(a7)
	move.w	0x2c(a7),d0
	lea	0x1ef934.l,a0
	st.b	_snd_busy.w
	moveq	#0x0,d1
	jsr	sndjt_sample_play
	clr.b	_snd_busy.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _PlayMusic (005C24): C: PlayMusic(n): stop the music and play track n from the track table at ROM
; 0x1E3B16; remembered in _saved_track.
_PlayMusic:
	movem.l	d3-d7/a2-a6,-(a7)
	st.b	_snd_busy.w
	jsr	sndjt_music_stop
	jsr	sndjt_stream_stop
	clr.b	_snd_busy.w
	st.b	_cur_track.w
	lea	0x1e3b16.l,a0
	move.w	0x2c(a7),d0
	add.w	d0,d0
	add.w	d0,d0
	movea.l	0(a0,d0.w),a0
	move.w	0x2c(a7),d0
	move.w	d0,_cur_track.w
	st.b	_snd_busy.w
	jsr	sndjt_music_start
	clr.b	_snd_busy.w
	move.w	0x2c(a7),_saved_track.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _StopMusic (005C74): C: StopMusic(): stop the music.
_StopMusic:
	movem.l	d3-d7/a2-a6,-(a7)
	st.b	_snd_busy.w
	jsr	sndjt_music_stop
	jsr	sndjt_stream_stop
	clr.b	_snd_busy.w
	st.b	_cur_track.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ResumeSound (005C96): C: ResumeSound(): play _saved_track again.
_ResumeSound:
	movem.l	d3-d7/a2-a6,-(a7)
	lea	0x1e3b16.l,a0
	move.w	_saved_track.w,d0
	add.w	d0,d0
	add.w	d0,d0
	movea.l	0(a0,d0.w),a0
	move.w	_saved_track.w,d0
	move.w	d0,_cur_track.w
	st.b	_snd_busy.w
	jsr	sndjt_music_start
	clr.b	_snd_busy.w
	move.w	_saved_track.w,_cur_track.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
	.byte	0x4e,0x75
; _PauseSound (005CD0): C: PauseSound(): stop the music (keeps _saved_track).
_PauseSound:
	movem.l	d3-d7/a2-a6,-(a7)
	st.b	_snd_busy.w
	jsr	sndjt_music_stop
	jsr	sndjt_stream_stop
	clr.b	_snd_busy.w
	st.b	_cur_track.w
	st.b	_cur_track.w
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _DrawObjects (005CF6): C: DrawObjects(): draw the objects on the visible tiles. Resets the 4 agent
; draw records, then walks the _grid rows under the view; each tile's list is drawn through the
; draw_kind table (util.s), first the objects in the upper half of the tile (y low byte < 0x80), then
; the lower half, for depth order; the frame's VDP work runs in between. Visible people go into
; _onscreen_list. Ends in util.s (draw_objects_end).
_DrawObjects:
	movem.l	d3-d7/a2-a6,-(a7)
	move.w	#0x8f02,0xc00004.l
	tst.b	_scroll_on.w
	bne.s	L_005D2C
	movea.w	_draw_buf_ofs.w,a0
	move.l	_agents+4.l,-0x3228(a0)
	move.l	_agents+0x58+4.l,-0x320c(a0)
	move.l	_agents+2*0x58+4.l,-0x31f0(a0)
	move.l	_agents+3*0x58+4.l,-0x31d4(a0)
L_005D2C:
	moveq	#0x3,d1
	lea	_agent_draw+0x10.w,a0
	adda.w	_draw_buf_ofs.w,a0
	moveq	#0x1c,d0
L_005D38:
	clr.w	-0x10(a0)
	move.w	a0,-0x2(a0)
	adda.w	d0,a0
	dbra	d1,L_005D38
	moveq	#0x10,d7
	sub.w	_free_effects.w,d7
	ext.l	d7
	btst.b	#0x0,_game_frame.w
	beq.s	L_005D5A
	bclr	#0x1e,d7
L_005D5A:
	moveq	#0x0,d0
	move.b	d0,_onscreen_mask.w
	move.w	#0xff88,_onscreen_room.w
	lea	_onscreen_list.w,a4
	move.w	_view_cell_y.l,d0
	move.w	d0,d6
	add.w	d0,d0
	add.w	_view_cell_y.l,d0
	lsl.w	#0x5,d0
	move.w	_view_cell_x.l,d5
	add.w	d5,d0
	lsr.w	#0x1,d5
	lea	_grid.l,a6
	adda.w	d0,a6
	move.w	#0x8c,d3
	sub.w	_view_cell_y.l,d3
	bmi.s	L_005D9C
	moveq	#0x0,d3
L_005D9C:
	asr.w	#0x1,d3
	addi.w	#0x800f,d3
	moveq	#0x16,d1
	move.w	#0x92,d2
	move.w	_view_cell_x.l,d0
	beq.s	L_005DC0
	subq.w	#0x1,d5
	subq.w	#0x2,a6
	subi.w	#0x94,d0
	bcs.s	L_005DC4
	beq.s	L_005DC0
	subq.w	#0x1,d1
	addq.w	#0x2,d2
L_005DC0:
	subq.w	#0x1,d1
	addq.w	#0x2,d2
L_005DC4:
	movem.w	d1-d3/d5-d6,-(a7)
	bset.b	#0x7,_vbl_refresh.w
; draw_objects_row (005DCE): Next row of tiles.
draw_objects_row:
	move.w	(a7),d7
	movea.l	_tile_map.w,a5
	move.w	0x8(a7),d0
	adda.w	0(a5,d0.w),a5
	adda.w	0x6(a7),a5
L_005DE0:
	moveq	#0x0,d6
	move.w	(a6)+,d6
	beq.w	L_005E6C
	lea	_objects.l,a0
	move.w	0(a0,d6.w),d0
	beq.s	L_005DFC
L_005DF4:
	move.w	d0,d6
	move.w	0(a0,d6.w),d0
	bne.s	L_005DF4
L_005DFC:
	move.b	d0,_item_sprite_count.w
	move.w	d6,-(a7)
L_005E02:
	lea	_objects.l,a3
	adda.w	d6,a3
	tst.b	0x7(a3)
	bmi.s	L_005E30
	movem.w	0x4(a3),d0-d1
	asr.w	#0x4,d0
	asr.w	#0x5,d1
	sub.w	_view_org_x.w,d0
	sub.w	_view_org_y.w,d1
	moveq	#0x8,d3
	add.b	0x16(a3),d3
	add.w	d3,d3
	add.w	d3,d3
	.word	0x4ebb,0x3072	; jsr $5ea0(pc, d3.w)
L_005E30:
	move.w	0x2(a3),d6
	bne.s	L_005E02
	move.w	(a7)+,d6
L_005E38:
	lea	_objects.l,a3
	adda.w	d6,a3
	tst.b	0x7(a3)
	bpl.s	L_005E66
	movem.w	0x4(a3),d0-d1
	asr.w	#0x4,d0
	asr.w	#0x5,d1
	sub.w	_view_org_x.w,d0
	sub.w	_view_org_y.w,d1
	moveq	#0x0,d3
	move.b	0x16(a3),d3
	add.w	d3,d3
	add.w	d3,d3
	jsr	draw_kind_table(pc,d3.w)
L_005E66:
	move.w	0x2(a3),d6
	bne.s	L_005E38
L_005E6C:
	addq.w	#0x1,a5
	dbra	d7,L_005DE0
	adda.w	0x2(a7),a6
	addq.w	#0x2,0x8(a7)
	subq.b	#0x1,0x5(a7)
	bne.w	draw_objects_row
	bclr.b	#0x7,_vbl_refresh.w
	bne.s	L_005EAA
	movem.l	d0-d7/a0-a6,-(a7)
	bsr.w	vblank_vdp_work
	tst.b	_ntsc_cycle.w
	beq.s	L_005EA6
	st.b	_snd_busy.w
	jsr	sndjt_update
	clr.b	_snd_busy.w
L_005EA6:
	movem.l	(a7)+,d0-d7/a0-a6
L_005EAA:
	tst.w	0x4(a7)
	bpl.s	draw_objects_end
	move.w	#0xb,0x4(a7)
	bset.b	#0x7,_vbl_refresh.w
