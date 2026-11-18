	.include	"hw.inc"
	.text
; Sound driver, 68000 side ("(c)1994 Images Software Ltd", jump table at snd_jump_table): YM2612 music
; through the Z80 driver, PSG effects and a sample stream. Names: decompiled/hw.inc.
	.globl	snd_jump_table
	.globl	sndjt_music_start
	.globl	sndjt_music_stop
	.globl	sndjt_update
	.globl	sndjt_sample_play
	.globl	sndjt_stream_stop
	.globl	snd_music_start
	.globl	music_load
	.globl	music_fade_tick
	.globl	snd_music_push
	.globl	snd_music_pop
	.globl	snd_stream_start
	.globl	snd_stream_stop
	.globl	snd_stream_feed
	.globl	snd_sfx_play
	.globl	snd_sfx_stop
	.globl	snd_update
	.globl	fm_music_tick
	.globl	fm_next_row
	.globl	fm_play_row
	.globl	fm_note_cell
	.globl	fm_effect
	.globl	fm_key_off
	.globl	fm_key_on
	.globl	fm_set_voice
	.globl	fm_set_note
	.globl	fm_add_volume
	.globl	z80_load_driver
	.globl	fm_key_codes
	.globl	fm_fnum_table
	.globl	fm_carriers
	.globl	psg_sfx_start
	.globl	psg_sfx_stop
	.globl	psg_sfx_update
	.globl	psg_latch_codes
	.globl	psg_vol_codes
	.globl	z80_driver
snd_jump_table:		; entry points; the state pointer (_snd_state) is the long just before it
sndjt_music_start:
	bra.w	snd_music_start
sndjt_music_stop:
	bra.w	snd_music_stop
sndjt_update:
	bra.w	snd_update
sndjt_sample_play:
	bra.w	snd_sample_play
sndjt_stream_stop:
	bra.w	snd_stream_stop_entry
sndjt_music_push:
	bra.w	snd_music_push
sndjt_music_pop:
	bra.w	snd_music_pop
sndjt_sfx_play:
	bra.w	snd_sfx_play
sndjt_sfx_stop:
	bra.w	snd_sfx_stop
	.ascii	"(c)1994 Images Software Ltd"
	.byte	0x00
; snd_music_start (00BD50): Driver entry: play track a0; snd_update loads it (music_load) after
; drv_track_delay frames.
snd_music_start:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	move.b	#0x1,drv_busy(a6)
	move.b	#0x5,drv_track_delay(a6)
	move.b	#0x1,drv_track_req(a6)
	move.l	a0,drv_track(a6)
	clr.b	drv_busy(a6)
	tst.b	drv_update_deferred(a6)
	beq.s	L_00BD80
	clr.b	drv_update_deferred(a6)
L_00BD80:
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; music_load (00BD86): Count drv_track_delay down; then silence the FM channels, clear the channel
; records, take the order list, patterns and voices from the track header at a0, load the Z80
; driver if it is not running, and wait for ZMB_READY. In: a4 = FM register list.
music_load:
	tst.b	drv_track_delay(a6)
	beq.s	L_00BD94
	subq.b	#0x1,drv_track_delay(a6)
	clr.b	(a4)+
	rts
L_00BD94:
	move.w	#0x7,drv_speed(a6)
	clr.w	drv_tick(a6)
	move.w	#0x100,Z80_RESET
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00BDB8:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00BDB8
	move.w	(a7)+,d0
	move.b	#0x40,d7
	moveq	#0x5,d0
L_00BDCC:
	.word	0xb03c,0x0002	; cmp.b #$2, d0
	bne.s	L_00BDDA
	move.b	#0xff,(a4)+
	move.b	#0x40,d7
L_00BDDA:
	moveq	#0x3,d6
	move.b	d7,d5
L_00BDDE:
	move.b	d5,(a4)+
	move.b	#0x7f,(a4)+
	addq.w	#0x4,d5
	dbra	d6,L_00BDDE
	bsr.w	fm_key_off
	addq.w	#0x1,d7
	dbra	d0,L_00BDCC
	moveq	#0x5,d0
	lea	drv_fm_chan(a6),a1
L_00BDFA:
	move.w	#0x13,d7
L_00BDFE:
	clr.b	(a1)+
	dbra	d7,L_00BDFE
	dbra	d0,L_00BDFA
	move.l	0x8(a0),d0
	add.l	a0,d0
	move.l	d0,drv_order(a6)
	move.l	0xc(a0),d0
	add.l	a0,d0
	move.l	d0,drv_patterns(a6)
	move.l	0x10(a0),d0
	add.l	a0,d0
	move.l	d0,drv_voices(a6)
	cmpi.b	#0x42,ZMB_READY
	beq.s	L_00BE54
	bsr.w	z80_load_driver
	move.w	#0x0,Z80_RESET
	move.b	#0x22,(a4)+
	move.b	#0x0,(a4)+
	move.b	#0x27,(a4)+
	move.b	#0x0,(a4)+
	move.b	#0x2b,(a4)+
	move.b	#0x0,(a4)+
L_00BE54:
	clr.b	(a4)+
	move.l	#0xdeadc0de,0xfffffc.l
	move.b	#0x1,drv_fm_on(a6)
	move.b	#0x1,ZMB_FM_FULL
	move.b	#0x1,ZMB_REPLAY
	move.w	#0x0,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
L_00BE86:
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00BE98:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00BE98
	move.w	(a7)+,d0
	move.b	ZMB_READY,d0
	move.w	#0x0,Z80_BUSREQ
	.word	0xb03c,0x0042	; cmp.b #$42, d0
	bne.s	L_00BE86
	clr.w	drv_tick(a6)
	clr.w	drv_rows_left(a6)
	clr.w	drv_order_pos(a6)
	clr.b	drv_row_read(a6)
	clr.l	drv_saved_order(a6)
	clr.b	drv_sfx_prio(a6)
	clr.b	drv_sfx_prio+1(a6)
	clr.b	drv_sfx_prio+2(a6)
	clr.b	drv_sfx_prio+3(a6)
	move.b	#0x1,drv_music_on(a6)
	clr.b	drv_track_req(a6)
	move.l	#0xdeaddead,drv_track(a6)
	rts
; snd_music_stop (00BEF2): Driver entry: stop the music; music_fade_tick keys off the channels
; drv_fade_count frames later.
snd_music_stop:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	tst.b	drv_fade(a6)
	bne.s	L_00BF24
	move.b	#0x1,drv_busy(a6)
	move.b	#0x1,drv_fade(a6)
	move.b	#0x5,drv_fade_count(a6)
	clr.b	drv_busy(a6)
	tst.b	drv_update_deferred(a6)
	beq.s	L_00BF24
	clr.b	drv_update_deferred(a6)
L_00BF24:
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; music_fade_tick (00BF2A): Count drv_fade_count down; at 0 key off every FM channel and clear
; drv_music_on. In: a4 = FM register list.
music_fade_tick:
	subq.b	#0x1,drv_fade_count(a6)
	bne.s	L_00BF68
	clr.b	drv_fade(a6)
	move.b	#0x40,d7
	moveq	#0x5,d0
L_00BF3A:
	.word	0xb03c,0x0002	; cmp.b #$2, d0
	bne.s	L_00BF48
	move.b	#0x40,d7
	move.b	#0xff,(a4)+
L_00BF48:
	moveq	#0x3,d6
	move.b	d7,d5
L_00BF4C:
	move.b	d5,(a4)+
	move.b	#0x7f,(a4)+
	addq.w	#0x4,d5
	dbra	d6,L_00BF4C
	addq.w	#0x1,d7
	dbra	d0,L_00BF3A
	moveq	#0x5,d0
L_00BF60:
	bsr.w	fm_key_off
	dbra	d0,L_00BF60
L_00BF68:
	clr.b	drv_music_on(a6)
	clr.b	(a4)+
	rts
; snd_music_push (00BF70): Driver entry: save the order list and position (once), then play order
; list a0 from position d0.
snd_music_push:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	tst.l	drv_saved_order(a6)
	bne.s	L_00BF96
	move.l	drv_order(a6),drv_saved_order(a6)
	move.w	drv_order_pos(a6),drv_saved_pos(a6)
	move.l	a0,drv_order(a6)
	move.w	d0,drv_order_pos(a6)
L_00BF96:
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; snd_music_pop (00BF9C): Driver entry: go back to the order list saved by snd_music_push.
snd_music_pop:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	tst.l	drv_saved_order(a6)
	beq.s	L_00BFBE
	move.l	drv_saved_order(a6),drv_order(a6)
	move.w	drv_saved_pos(a6),drv_order_pos(a6)
	clr.l	drv_saved_order(a6)
L_00BFBE:
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; snd_sample_play (00BFC4): Driver entry: play sample d0 from the 16-byte entry table a0 (+0 data,
; +4 length, +6 loop data, +0xa loop length, +0xc priority) unless a higher-priority sample is
; playing; snd_update starts the stream.
snd_sample_play:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	moveq	#0x0,d2
	move.w	d0,d2
	asl.w	#0x4,d2
	move.b	0xc(a0,d2.w),d0
	cmp.b	drv_stream_prio(a6),d0
	bmi.w	L_00C028
	move.b	0xc(a0,d2.w),drv_stream_prio(a6)
	move.l	0(a0,d2.w),d0
	lea	0(a0,d0.l),a1
	move.l	a1,drv_stream_src(a6)
	move.w	0x4(a0,d2.w),drv_stream_len(a6)
	move.l	0x6(a0,d2.w),d0
	lea	0(a0,d0.l),a1
	move.l	a1,drv_stream_loop(a6)
	move.w	0xa(a0,d2.w),drv_stream_loop_len(a6)
	move.l	#0xa01800,drv_stream_dst(a6)
	move.b	#0x1,drv_stream_req(a6)
	clr.b	drv_busy(a6)
	tst.b	drv_update_deferred(a6)
	beq.s	L_00C028
	clr.b	drv_update_deferred(a6)
L_00C028:
	clr.b	drv_busy(a6)
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; snd_stream_start (00C032): Start the sample stream: wait until the Z80 is idle, pre-fill two blocks,
; pass the length to the Z80. In: a6 = driver state.
snd_stream_start:
	movem.l	d0-d7/a0-a6,-(a7)
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00C048:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00C048
	move.w	(a7)+,d0
L_00C056:
	tst.b	ZMB_STREAM_ON
	beq.s	L_00C090
	move.w	#0x0,Z80_BUSREQ
	move.w	#0x100,d0
L_00C06A:
	dbra	d0,L_00C06A
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00C080:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00C080
	move.w	(a7)+,d0
	bra.s	L_00C056
L_00C090:
	move.b	#0x1,ZMB_FEED_LOCK
	bsr.w	snd_stream_feed
	move.b	#0x1,ZMB_FEED_LOCK
	bsr.w	snd_stream_feed
	move.b	#0x1,ZMB_STREAM_ON
	move.w	drv_stream_len(a6),d0
	subq.w	#0x1,d0
	move.b	d0,ZMB_STREAM_LEN_LO
	lsr.w	#0x8,d0
	move.b	d0,ZMB_STREAM_LEN_HI
	clr.b	drv_stream_req(a6)
	move.w	#0x0,Z80_BUSREQ
	movem.l	(a7)+,d0-d7/a0-a6
	rts
; snd_stream_stop_entry (00C0D6): Driver entry: returns at once (the branch skips snd_stream_stop).
snd_stream_stop_entry:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	bra.s	L_00C132

; snd_stream_stop (00C0E4): Stop the sample stream (entered with d0-d7/a0-a6 saved by snd_stream_stop_entry);
; runs a deferred frame update.
snd_stream_stop:
	clr.w	drv_stream_len(a6)
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00C0FA:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00C0FA
	move.w	(a7)+,d0
	clr.b	ZMB_FEED_LOCK
	move.b	#0x1,ZMB_STREAM_CNT_LO
	clr.b	ZMB_STREAM_CNT_HI
	move.w	#0x0,Z80_BUSREQ
	clr.b	drv_busy(a6)
	tst.b	drv_update_deferred(a6)
	beq.s	L_00C132
	bsr.w	snd_update
L_00C132:
	movem.l	(a7)+,d0-d7/a0-a6
	rts

; snd_stream_feed (00C138): Copy the next 128-byte stream block into the Z80 ring buffer (wraps to
; drv_stream_loop at the end when looping).
snd_stream_feed:
	move.w	drv_stream_len(a6),d0
	beq.w	L_00C1E2
	tst.b	ZMB_STREAM_ON
	bne.w	L_00C1CA
	tst.b	ZMB_FEED_LOCK
	beq.w	L_00C1D2
	movem.l	d0-d2/a0-a1,-(a7)
	movea.l	drv_stream_src(a6),a0
	movea.l	drv_stream_dst(a6),a1
	move.w	drv_stream_len(a6),d0
	.word	0xb07c,0x0080	; cmp.w #$80, d0
	bpl.s	L_00C1A4
	clr.w	drv_stream_len(a6)
	subq.w	#0x1,d0
	move.w	drv_stream_loop_len(a6),d1
	beq.s	L_00C1B0
	add.w	d0,d1
	subi.w	#0x80,d1
	move.w	d1,drv_stream_len(a6)
	move.b	#0xff,ZMB_STREAM_CNT_LO
	move.b	#0xff,ZMB_STREAM_CNT_HI
	move.w	#0x7f,d2
L_00C194:
	move.b	(a0)+,(a1)+
	subq.w	#0x1,d0
	bne.s	L_00C19E
	movea.l	drv_stream_loop(a6),a0
L_00C19E:
	dbra	d2,L_00C194
	bra.s	L_00C1B6
L_00C1A4:
	subi.w	#0x80,d0
	move.w	d0,drv_stream_len(a6)
	move.w	#0x7f,d0
L_00C1B0:
	move.b	(a0)+,(a1)+
	dbra	d0,L_00C1B0
L_00C1B6:
	move.l	a0,drv_stream_src(a6)
	clr.b	ZMB_FEED_LOCK
	eori.b	#0x80,0xcf(a6)
	movem.l	(a7)+,d0-d2/a0-a1
L_00C1CA:
	clr.b	ZMB_FEED_LOCK
	rts
L_00C1D2:
	clr.b	ZMB_FEED_LOCK
	tst.b	ZMB_STREAM_PLAYING
	beq.s	L_00C1E2
	rts
L_00C1E2:
	move.b	#0x0,drv_stream_prio(a6)
	rts

; snd_sfx_play (00C1EA): Driver entry: start PSG effect d0 from the effect table a0, d1 = transpose.
snd_sfx_play:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	bsr.w	psg_sfx_start
	movem.l	(a7)+,d0-d7/a0-a6
	rts

; snd_sfx_stop (00C200): Driver entry: stop PSG effect d0.
snd_sfx_stop:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	bsr.w	psg_sfx_stop
	movem.l	(a7)+,d0-d7/a0-a6
	rts

; snd_update (00C216): Driver entry, once per frame: run commands, the music tick and the PSG
; effects, then hand the FM register list to the Z80.
snd_update:
	movem.l	d0-d7/a0-a6,-(a7)
	lea	snd_jump_table(pc),a6
	movea.l	-0x4(a6),a6
	tst.b	drv_busy(a6)
	beq.s	L_00C234
	move.b	#0x1,drv_update_deferred(a6)
	movem.l	(a7)+,d0-d7/a0-a6
	rts
L_00C234:
	tst.b	drv_stream_req(a6)
	beq.s	L_00C23E
	bsr.w	snd_stream_start
L_00C23E:
	tst.b	0xd8(a6)
	beq.s	L_00C25A
	tst.b	0xd7(a6)
	bne.s	L_00C25A
	lea	drv_fm_list(a6),a4
	movea.l	0xde(a6),a0
	bsr.w	music_load
	bra.w	L_00C2B0
L_00C25A:
	lea	drv_fm_list(a6),a4
	tst.b	0xd7(a6)
	beq.s	L_00C26C
	bsr.w	music_fade_tick
	bra.w	L_00C2B0
L_00C26C:
	tst.b	drv_fm_on(a6)
	beq.w	L_00C320
	tst.b	drv_music_on(a6)
	bne.s	L_00C2AA
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00C28C:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00C28C
	move.w	(a7)+,d0
	cmpi.b	#0x42,ZMB_READY
	bne.w	L_00C320
	bra.w	L_00C30A
L_00C2AA:
	bsr.w	fm_music_tick
	clr.b	(a4)+
L_00C2B0:
	move.w	#0x100,Z80_BUSREQ
	move.w	#0x100,Z80_RESET
	move.w	d0,-(a7)
L_00C2C2:
	move.w	Z80_BUSREQ,d0
	btst	#0x8,d0
	bne.s	L_00C2C2
	move.w	(a7)+,d0
	cmpi.b	#0x42,ZMB_READY
	bne.s	L_00C320
	tst.b	ZMB_FM_FULL
	beq.s	L_00C2EE
	movea.l	drv_fm_wptr(a6),a3
	subq.w	#0x1,a3
	move.b	#0xfe,(a3)+
	bra.s	L_00C2F4
L_00C2EE:
	lea	Z80_FM_BUF,a3
L_00C2F4:
	lea	drv_fm_list(a6),a2
L_00C2F8:
	move.b	(a2)+,(a3)+
	cmpa.l	a2,a4
	bne.s	L_00C2F8
	move.l	a3,drv_fm_wptr(a6)
	move.b	#0x1,ZMB_FM_FULL
L_00C30A:
	bsr.w	snd_stream_feed
	bsr.w	psg_sfx_update
L_00C312:
	move.w	#0x0,Z80_BUSREQ
	movem.l	(a7)+,d0-d7/a0-a6
	rts
L_00C320:
	bra.s	L_00C312

; fm_music_tick (00C322): Music tick: pitch slides, vibrato and volume slides on the 6 FM channels;
; every drv_speed ticks fetch a row, play it on the next tick. a4 = FM list.
fm_music_tick:
	tst.w	drv_tick(a6)
	.word	0x6700,0x0102	; beq.w $c42a
	subq.w	#0x1,drv_tick(a6)
	.word	0x6700,0x00fa	; beq.w $c42a
	move.b	drv_row_read(a6),d2
	.word	0x6600,0x015e	; bne.w $c496
	clr.b	drv_row_read(a6)
	lea	drv_fm_chan(a6),a3
	move.w	#0xa4,d2
	move.w	#0xa0,d1
	moveq	#0x5,d0
L_00C34C:
	.word	0xb03c,0x0002	; cmp.b #$2, d0
	bne.s	L_00C35E
	move.w	#0xa4,d2
	move.w	#0xa0,d1
	move.b	#0xff,(a4)+
L_00C35E:
	moveq	#0x0,d5
	add.w	fmc_slide(a3),d5
	move.b	fmc_vib_depth(a3),d3
	beq.s	L_00C37E
	ext.w	d3
	add.w	d3,d5
	subq.b	#0x1,fmc_vib_count(a3)
	bne.s	L_00C37E
	neg.b	fmc_vib_depth(a3)
	move.b	fmc_vib_len(a3),fmc_vib_count(a3)
L_00C37E:
	tst.w	d5
	.word	0x6762	; beq.b $c3e4
	.word	0x3e2b,0x0000	; move.w $0(a3), d7
	move.w	d7,d6
	andi.w	#0x7ff,d7
	subi.w	#0x269,d7
	rol.w	#0x5,d6
	andi.w	#0x7,d6
	add.w	d5,d7
	tst.w	d5
	bpl.s	L_00C3AC
	tst.w	d7
	bpl.s	L_00C3BE
L_00C3A0:
	addi.w	#0x267,d7
	subq.w	#0x1,d6
	tst.w	d7
	bmi.s	L_00C3A0
	bra.s	L_00C3BE
L_00C3AC:
	.word	0xbe7c,0x0267	; cmp.w #$267, d7
	bmi.s	L_00C3BE
L_00C3B2:
	subi.w	#0x267,d7
	addq.w	#0x1,d6
	.word	0xbe7c,0x0267	; cmp.w #$267, d7
	bpl.s	L_00C3B2
L_00C3BE:
	addi.w	#0x269,d7
	ror.w	#0x5,d6
	or.w	d6,d7
	move.w	fmc_target(a3),d4
	beq.s	L_00C3E4
	tst.w	d5
	bmi.s	L_00C3E0
	cmp.w	d7,d4
	bpl.s	L_00C3E4
L_00C3D4:
	move.w	d4,d7
	clr.w	fmc_slide(a3)
	clr.w	fmc_target(a3)
	bra.s	L_00C3E4
L_00C3E0:
	cmp.w	d7,d4
	bpl.s	L_00C3D4
L_00C3E4:
	tst.b	fmc_vol_slide(a3)
	beq.s	L_00C3FA
	movem.w	d0-d1,-(a7)
	move.b	fmc_vol_slide(a3),d1
	bsr.w	fm_add_volume
	movem.w	(a7)+,d0-d1
L_00C3FA:
	cmpi.w	#0xffff,fmc_saved_freq(a3)
	bne.s	L_00C408
	clr.w	fmc_saved_freq(a3)
	.word	0x6008	; bra.b $c410
L_00C408:
	tst.w	d5
	.word	0x6710	; beq.b $c41c
	.word	0x3747,0x0000	; move.w d7, $0(a3)
L_00C410:
	move.b	d2,(a4)+
	.word	0x18eb,0x0000	; move.b $0(a3), (a4)+
	move.b	d1,(a4)+
	move.b	0x1(a3),(a4)+
L_00C41C:
	addq.w	#0x1,d1
	addq.w	#0x1,d2
	lea	FMC_SIZE(a3),a3
	dbra	d0,L_00C34C
	rts
fm_next_row:
	move.w	drv_speed(a6),drv_tick(a6)
	movea.l	drv_order(a6),a0
	movea.l	drv_patterns(a6),a1
	movea.l	drv_row_ptr(a6),a2
	subq.w	#0x1,drv_rows_left(a6)
	bpl.s	L_00C470
	moveq	#0x0,d1
	move.w	drv_order_pos(a6),d0
	move.w	0(a0,d0.w),d1
	bpl.s	L_00C454
	clr.w	drv_order_pos(a6)
	move.w	(a0),d1
L_00C454:
	addq.w	#0x2,drv_order_pos(a6)
	asl.l	#0x8,d1
	add.l	d1,d1
	move.l	d1,d2
	add.l	d1,d1
	add.l	d2,d1
	lea	0(a1,d1.l),a2
	move.l	a2,drv_row_ptr(a6)
	move.w	#0x3f,drv_rows_left(a6)
L_00C470:
	moveq	#0x0,d0
	moveq	#0x5,d7
L_00C474:
	tst.b	0x1(a2)
	beq.s	L_00C486
	cmpi.b	#0x3,0x2(a2)
	beq.s	L_00C486
	bsr.w	fm_key_off
L_00C486:
	addq.w	#0x4,a2
	addq.w	#0x1,d0
	dbra	d7,L_00C474
	move.b	#0x1,drv_row_read(a6)
	rts
fm_play_row:
	lea	drv_fm_chan(a6),a3
	clr.b	drv_row_read(a6)
	movea.l	drv_row_ptr(a6),a2
	moveq	#0x5,d7
	moveq	#0x0,d0
L_00C4A6:
	.word	0xbe3c,0x0002	; cmp.b #$2, d7
	bne.s	L_00C4B0
	move.b	#0xff,(a4)+
L_00C4B0:
	move.l	(a2)+,d1
	bsr.w	fm_note_cell
	addq.b	#0x1,d0
	lea	FMC_SIZE(a3),a3
	dbra	d7,L_00C4A6
	move.l	a2,drv_row_ptr(a6)
	rts

; fm_note_cell (00C4C6): Play one note cell d1 (note, voice, effect, param) on channel d0, a3 = channel.
fm_note_cell:
	move.l	d7,-(a7)
	move.w	d0,-(a7)
	moveq	#0x0,d7
	.word	0xb03c,0x0003	; cmp.b #$3, d0
	bmi.s	L_00C4D4
	subq.b	#0x3,d0
L_00C4D4:
	move.w	d1,d2
	rol.w	#0x8,d2
	.word	0x1d42,0x0000	; move.b d2, $0(a6)
	move.l	d1,d2
	rol.l	#0x8,d2
	andi.l	#0xff,d2
	bne.s	L_00C4F8
	move.l	d1,d3
	andi.l	#0xff0000,d3
	beq.s	L_00C50E
	move.b	fmc_voice(a3),d2
	moveq	#0x1,d7
L_00C4F8:
	move.b	d2,fmc_voice(a3)
	move.w	d0,d3
	move.w	(a7),d0
	bsr.w	fm_key_off
	move.w	d3,d0
	move.w	d3,-(a7)
	bsr.w	fm_set_voice
	move.w	(a7)+,d0
L_00C50E:
	move.l	d1,d2
	swap	d2
	andi.l	#0xff,d2
	beq.s	L_00C51E
	bsr.w	fm_set_note
L_00C51E:
	.word	0x142e,0x0000	; move.b $0(a6), d2
	bsr.w	fm_effect
	move.l	d1,d2
	andi.l	#0xff0000,d2
	beq.s	L_00C536
	move.w	(a7),d0
	bsr.w	fm_key_on
L_00C536:
	move.w	(a7)+,d0
	move.l	(a7)+,d7
	rts

; fm_effect (00C53C): Effect d2 with parameter d1 (MOD style: 1/2 slide, 3 tone porta, 4 vibrato,
; a volume slide, d pattern break, e key off, f speed; anything else resets).
fm_effect:
	tst.b	d2
	.word	0x6700,0x00a0	; beq.w $c5e0
	clr.w	fmc_slide(a3)
	.word	0xb43c,0x0001	; cmp.b #$1, d2
	bne.s	L_00C558
L_00C54C:
	clr.b	fmc_slide(a3)
	move.b	d1,0x3(a3)
	.word	0x6000,0x00b4	; bra.w $c60a
L_00C558:
	.word	0xb43c,0x0002	; cmp.b #$2, d2
	bne.s	L_00C56C
L_00C55E:
	moveq	#0x0,d3
	move.b	d1,d3
	neg.w	d3
	move.w	d3,fmc_slide(a3)
	.word	0x6000,0x00a0	; bra.w $c60a
L_00C56C:
	.word	0xb43c,0x0003	; cmp.b #$3, d2
	.word	0x660c	; bne.b $c57e
	move.w	fmc_target(a3),d3
	.word	0xb66b,0x0000	; cmp.w $0(a3), d3
	bmi.s	L_00C55E
	bra.s	L_00C54C
L_00C57E:
	.word	0xb43c,0x0004	; cmp.b #$4, d2
	bne.s	L_00C5A4
	move.b	d1,d3
	.word	0x6700,0x0082	; beq.w $c60a
	andi.b	#0xf,d3
	move.b	d3,fmc_vib_depth(a3)
	move.b	d1,d3
	lsr.b	#0x4,d3
	move.b	d3,fmc_vib_count(a3)
	asl.b	#0x1,d3
	move.b	d3,fmc_vib_len(a3)
	.word	0x6000,0x0068	; bra.w $c60a
L_00C5A4:
	.word	0xb43c,0x000a	; cmp.b #$a, d2
	bne.w	L_00C5B2
	move.b	d1,fmc_vol_slide(a3)
	.word	0x6058	; bra.b $c60a
L_00C5B2:
	.word	0xb43c,0x000d	; cmp.b #$d, d2
	bne.s	L_00C5BE
	clr.w	drv_rows_left(a6)
	.word	0x604c	; bra.b $c60a
L_00C5BE:
	.word	0xb43c,0x000f	; cmp.b #$f, d2
	bne.s	L_00C5D4
	moveq	#0x0,d3
	move.b	d1,d3
	move.w	d3,drv_speed(a6)
	subq.w	#0x1,d3
	move.w	d3,drv_tick(a6)
	.word	0x6036	; bra.b $c60a
L_00C5D4:
	.word	0xb43c,0x000e	; cmp.b #$e, d2
	bne.s	L_00C5E0
	bsr.w	fm_key_off
	.word	0x602a	; bra.b $c60a
L_00C5E0:
	clr.w	fmc_slide(a3)
	clr.w	fmc_target(a3)
	tst.b	fmc_vib_depth(a3)
	.word	0x670c	; beq.b $c5fa
	.word	0x376b,0x0010,0x0000	; move.w $10(a3), $0(a3)
	move.w	#0xffff,fmc_saved_freq(a3)
L_00C5FA:
	clr.b	fmc_vib_depth(a3)
	clr.b	fmc_vib_count(a3)
	clr.b	fmc_vib_len(a3)
	clr.b	fmc_vol_slide(a3)
L_00C60A:
	rts

; fm_key_off (00C60C): Key off FM channel d0.
fm_key_off:
	movem.l	d6/a6,-(a7)
	lea	fm_key_codes(pc),a6
	move.b	0(a6,d0.w),d6
	move.b	#0x28,(a4)+
	move.b	d6,(a4)+
	movem.l	(a7)+,d6/a6
	rts

; fm_key_on (00C624): Key on all operators of FM channel d0.
fm_key_on:
	movem.l	d6/a6,-(a7)
	lea	fm_key_codes(pc),a6
	move.b	0(a6,d0.w),d6
	ori.b	#0xf0,d6
	move.b	#0x28,(a4)+
	move.b	d6,(a4)+
	movem.l	(a7)+,d6/a6
	rts

; fm_set_voice (00C640): Load voice d2 (1-based) into FM channel d0; d7 = 1 keeps the volume, else
; effect c sets volume d1.
fm_set_voice:
	subq.w	#0x1,d2
	movea.l	drv_voices(a6),a0
	add.w	d2,d2
	move.w	d2,d3
	asl.w	#0x2,d2
	add.w	d2,d3
	add.w	d2,d2
	add.w	d3,d2
	lea	0(a0,d2.w),a0
	move.b	0x4(a0),fmc_tl(a3)
	move.b	0x5(a0),0xa(a3)
	move.b	0x6(a0),0xb(a3)
	move.b	0x7(a0),0xc(a3)
	moveq	#0x30,d6
	add.w	d0,d6
	moveq	#0x3,d5
L_00C674:
	move.b	d6,(a4)+
	move.b	(a0)+,(a4)+
	addq.w	#0x4,d6
	dbra	d5,L_00C674
	tst.b	d7
	beq.s	L_00C68C
	moveq	#0x0,d3
	move.b	fmc_vol(a3),d3
	.word	0x6730	; beq.b $c6ba
	.word	0x6012	; bra.b $c69e
L_00C68C:
	.word	0x0c2e,0x000c,0x0000	; cmpi.b #$c, $0(a6)
	bne.s	L_00C6BA
	move.b	#0x7f,d3
	sub.b	d1,d3
	move.b	d3,fmc_vol(a3)
L_00C69E:
	move.w	#0x3,d5
L_00C6A2:
	move.b	(a0)+,d4
	add.b	d3,d4
	bpl.s	L_00C6AC
	move.b	#0x7f,d4
L_00C6AC:
	move.b	d6,(a4)+
	move.b	d4,(a4)+
	addq.w	#0x4,d6
	dbra	d5,L_00C6A2
	moveq	#0x3,d4
	bra.s	L_00C6BC
L_00C6BA:
	moveq	#0x4,d4
L_00C6BC:
	moveq	#0x3,d5
L_00C6BE:
	move.b	d6,(a4)+
	move.b	(a0)+,(a4)+
	addq.w	#0x4,d6
	dbra	d5,L_00C6BE
	dbra	d4,L_00C6BC
	move.w	#0x3,d5
L_00C6D0:
	move.b	d6,(a4)+
	move.b	#0x0,(a4)+
	addq.w	#0x4,d6
	dbra	d5,L_00C6D0
	move.w	#0xb0,d6
	add.w	d0,d6
	move.b	d6,(a4)+
	move.b	(a0)+,(a4)+
	move.b	-0x1(a0),d5
	andi.b	#0x7,d5
	move.b	d5,fmc_algo(a3)
	addq.w	#0x4,d6
	move.b	d6,(a4)+
	move.b	(a0)+,(a4)+
	rts

; fm_set_note (00C6FA): Note d2 (1-based, 12 per octave) -> block/F-number for channel d0 (only the
; portamento target with effect 3).
fm_set_note:
	subq.w	#0x1,d2
	divu.w	#0xc,d2
	move.l	d2,d3
	andi.l	#0xffff,d2
	swap	d3
	andi.l	#0xffff,d3
	add.w	d3,d3
	lea	fm_fnum_table(pc),a0
	move.w	0(a0,d3.w),d3
	asl.w	#0x3,d2
	asl.w	#0x8,d2
	or.w	d3,d2
	.word	0x0c2e,0x0003,0x0000	; cmpi.b #$3, $0(a6)
	bne.s	L_00C72E
	move.w	d2,fmc_target(a3)
	rts
L_00C72E:
	.word	0x3742,0x0000	; move.w d2, $0(a3)
	move.w	d2,fmc_saved_freq(a3)
	move.w	#0xa4,d4
	add.w	d0,d4
	move.b	d2,d3
	rol.w	#0x8,d2
	move.b	d4,(a4)+
	move.b	d2,(a4)+
	subq.w	#0x4,d4
	move.b	d4,(a4)+
	move.b	d3,(a4)+
	rts

; fm_add_volume (00C74C): Add d1 to the total level of the carrier operators of channel d0 (clamped).
fm_add_volume:
	moveq	#0x0,d5
	move.b	d1,d5
	lea	fm_carriers(pc),a0
	moveq	#0x0,d2
	move.b	fmc_algo(a3),d2
	asl.w	#0x2,d2
	adda.l	0(a0,d2.w),a0
	.word	0xb03c,0x0003	; cmp.b #$3, d0
	bmi.s	L_00C76C
	subq.b	#0x3,d0
	moveq	#0x40,d2
	add.b	d0,d2
L_00C76C:
	moveq	#0x0,d3
	move.b	(a0)+,d3
	bmi.s	L_00C798
	move.b	fmc_tl(a3,d3.w),d4
	tst.b	d1
	bmi.s	L_00C784
	add.b	d1,d4
	bpl.s	L_00C78A
	move.b	#0x7f,d4
	bra.s	L_00C78A
L_00C784:
	add.b	d1,d4
	bpl.s	L_00C78A
	moveq	#0x0,d4
L_00C78A:
	move.b	d4,fmc_tl(a3,d3.w)
	asl.w	#0x2,d3
	add.w	d2,d3
	move.b	d3,(a4)+
	move.b	d4,(a4)+
	bra.s	L_00C76C
L_00C798:
	rts

; z80_load_driver (00C79A): Copy z80_driver into Z80 RAM.
z80_load_driver:
	.word	0x41fa,0x027e	; lea.l z80_driver(pc), a0
	lea	Z80_RAM,a1
	move.l	#0x176,d0
L_00C7AA:
	move.b	(a0)+,(a1)+
	dbra	d0,L_00C7AA
	rts

; FM tables of the sound driver.
fm_key_codes:		; channel code for register 0x28 (key on/off)
	.byte	0x0,0x1,0x2,0x4,0x5,0x6
fm_fnum_table:		; F-numbers of the 12 notes of an octave
	.word	0x269,0x28d,0x2b4,0x2dd,0x309,0x337,0x368,0x39c,0x3d3,0x40d,0x44b,0x48c
fm_carriers:		; per algorithm: offset of its list of carrier operators (fmc_tl index, 0xff = end)
	.long	0x20,0x22,0x24,0x26,0x28,0x2b,0x2f,0x33
	.byte	0x3,0xff,0x3,0xff,0x3,0xff,0x3,0xff,0x2,0x3,0xff,0x1,0x2,0x3,0xff,0x1,0x2,0x3,0xff,0x0,0x1,0x2,0x3,0xff

; psg_sfx_start (00C808): Start PSG effect d0 of table a0 if its priority is not lower than the one
; playing on its channel; d1 = transpose.
psg_sfx_start:
	lea	drv_sfx_prio(a6),a1
	move.b	d0,d6
	asl.w	#0x2,d0
	move.w	d0,d7
	add.w	d0,d0
	add.w	d7,d0
	moveq	#0x0,d3
	move.b	0x4(a0,d0.w),d3
	move.b	0x5(a0,d0.w),d2
	cmp.b	0(a1,d3.w),d2
	bmi.s	L_00C87C
	tst.b	0(a1,d3.w)
	beq.s	L_00C84C
	move.b	#0x9f,PSG_PORT
	move.b	#0xbf,PSG_PORT
	move.b	#0xdf,PSG_PORT
	move.b	#0xff,PSG_PORT
L_00C84C:
	move.b	d2,0(a1,d3.w)
	move.b	d6,0x4(a1,d3.w)
	lea	drv_psg_chan(a6),a1
	asl.w	#0x2,d3
	move.w	d3,d7
	asl.w	#0x3,d3
	add.w	d7,d3
	add.w	0x6(a0,d0.w),d1
	move.w	d1,0x1e(a1,d3.w)
	move.l	0(a0,d0.w),d2
	add.l	a0,d2
	move.l	d2,0(a1,d3.w)
	move.l	0x8(a0,d0.w),d2
	add.l	a0,d2
	move.l	d2,0x20(a1,d3.w)
L_00C87C:
	rts

; psg_sfx_stop (00C87E): Stop PSG effect d0 (jumps to its end script).
psg_sfx_stop:
	lea	drv_sfx_prio(a6),a1
	lea	drv_psg_chan(a6),a2
	moveq	#0x3,d1
	moveq	#0x0,d2
L_00C88A:
	tst.b	(a1)+
	beq.s	L_00C894
	cmp.b	0x3(a1),d0
	beq.s	L_00C89E
L_00C894:
	lea	PSGC_SIZE(a2),a2
	dbra	d1,L_00C88A
	rts
L_00C89E:
	.word	0x256a,0x0020,0x0000	; move.l $20(a2), $0(a2)

; psg_sfx_update (00C8A4): Run the effect scripts of the 4 PSG channels (high nibble = command,
; low nibble = PSG voice).
psg_sfx_update:
	lea	drv_sfx_prio(a6),a1
	lea	drv_psg_chan(a6),a2
	.word	0x49fa,0x0164	; lea.l psg_latch_codes(pc), a4
	.word	0x4bfa,0x0163	; lea.l psg_vol_codes(pc), a5
	moveq	#0x3,d7
L_00C8B6:
	tst.b	(a1)+
	.word	0x6700,0x014e	; beq.w $ca08
	.word	0x266a,0x0000	; movea.l $0(a2), a3
	move.b	psgc_wait(a2),d0
	beq.s	L_00C8D0
	subq.b	#0x1,d0
	move.b	d0,psgc_wait(a2)
	bra.w	L_00CA04
L_00C8D0:
	move.b	(a3)+,d0
	move.b	d0,d1
	lsr.b	#0x4,d1
	andi.l	#0xf,d1
	andi.l	#0xf,d0
	.word	0xb23c,0x0001	; cmp.b #$1, d1
	bne.s	L_00C91A
	move.b	0(a4,d0.w),d2
	move.b	(a3)+,d3
	asl.w	#0x8,d3
	move.b	(a3)+,d3
	add.w	d0,d0
	move.w	d3,psgc_tone(a2,d0.w)
L_00C8F8:
	add.w	psgc_transpose(a2),d3
	move.b	d3,d4
	andi.b	#0xf,d4
	or.b	d4,d2
	move.b	d2,PSG_PORT
	move.w	d3,d4
	lsr.w	#0x4,d4
	andi.b	#0x3f,d4
	move.b	d4,PSG_PORT
	bra.s	L_00C8D0
L_00C91A:
	.word	0xb23c,0x0002	; cmp.b #$2, d1
	bne.s	L_00C938
	move.b	0(a4,d0.w),d2
	add.w	d0,d0
	move.w	psgc_tone(a2,d0.w),d3
	move.b	(a3)+,d4
	asl.w	#0x8,d4
	move.b	(a3)+,d4
	add.w	d4,d3
	move.w	d3,psgc_tone(a2,d0.w)
	bra.s	L_00C8F8
L_00C938:
	.word	0xb23c,0x0003	; cmp.b #$3, d1
	bne.s	L_00C94A
	ori.b	#0xe0,d0
	move.b	d0,PSG_PORT
	bra.s	L_00C8D0
L_00C94A:
	.word	0xb23c,0x0004	; cmp.b #$4, d1
	bne.s	L_00C966
	move.b	0(a5,d0.w),d2
	move.b	(a3)+,d3
	or.b	d3,d2
	move.b	d2,PSG_PORT
	move.b	d3,psgc_vol(a2,d0.w)
	bra.w	L_00C8D0
L_00C966:
	.word	0xb23c,0x0005	; cmp.b #$5, d1
	bne.s	L_00C974
	move.b	d0,psgc_wait(a2)
	bra.w	L_00CA04
L_00C974:
	.word	0xb23c,0x0006	; cmp.b #$6, d1
	bne.s	L_00C98A
	move.b	(a3)+,d2
	move.b	d2,psgc_loop_count(a2,d0.w)
	asl.w	#0x2,d0
	move.l	a3,psgc_loop_ptr(a2,d0.w)
	bra.w	L_00C8D0
L_00C98A:
	.word	0xb23c,0x0007	; cmp.b #$7, d1
	bne.s	L_00C9A2
	subq.b	#0x1,psgc_loop_count(a2,d0.w)
	beq.w	L_00C8D0
	asl.w	#0x2,d0
	movea.l	psgc_loop_ptr(a2,d0.w),a3
	bra.w	L_00C8D0
L_00C9A2:
	.word	0xb23c,0x0008	; cmp.b #$8, d1
	bne.s	L_00C9CC
	move.b	0(a5,d0.w),d2
	move.b	(a3)+,d3
	move.b	psgc_vol(a2,d0.w),d4
	add.b	d3,d4
	.word	0xb83c,0x0010	; cmp.b #$10, d4
	bmi.s	L_00C9BC
	moveq	#0xf,d4
L_00C9BC:
	or.b	d4,d2
	move.b	d2,PSG_PORT
	move.b	d4,psgc_vol(a2,d0.w)
	bra.w	L_00C8D0
L_00C9CC:
	.word	0xb23c,0x0009	; cmp.b #$9, d1
	bne.s	L_00C9E6
	move.b	(a3)+,d3
	btst	#0x7,d3
	beq.s	L_00C9E0
	ori.l	#0xffffff00,d3
L_00C9E0:
	adda.l	d3,a3
	bra.w	L_00C8D0
L_00C9E6:
	.word	0xb23c,0x000a	; cmp.b #$a, d1
	bne.s	L_00C9FA
	move.b	(a3)+,d3
	asl.w	#0x8,d3
	move.b	(a3)+,d3
	add.w	d3,psgc_transpose(a2)
	bra.w	L_00C8D0
L_00C9FA:
	.word	0xb23c,0x000f	; cmp.b #$f, d1
	bne.s	L_00CA04
	clr.b	-0x1(a1)
L_00CA04:
	.word	0x254b,0x0000	; move.l a3, $0(a2)
L_00CA08:
	lea	PSGC_SIZE(a2),a2
	dbra	d7,L_00C8B6
	rts
psg_latch_codes:	; PSG latch byte of tone voices 0-2
	.byte	0x80,0xa0,0xc0
psg_vol_codes:		; PSG latch byte of volume voices 0-3
	.byte	0x90,0xb0,0xd0,0xf0,0x00
z80_driver:		; Z80 program (0x177 bytes, loaded at Z80 0x0000): writes the FM register lists
			; from Z80_FM_BUF to the YM2612 and plays the sample stream through the DAC
	.byte	0xf3,0x21,0x77,0x02,0xf9,0xaf,0x32,0xfe,0x1f,0xdd,0x21,0x00,0x40,0xfd,0x21,0x00
	.byte	0x40,0xcd,0xad,0x00,0x21,0x00,0x1f,0x36,0x42,0xaf,0x23,0x77,0x3c,0x01,0x00,0x10
	.byte	0xaf,0x32,0xf0,0x1f,0xcd,0x70,0x01,0xfd,0x36,0x00,0x2b,0xfd,0x36,0x01,0x00,0xcd
	.byte	0xd9,0x00,0x3a,0xf0,0x1f,0xb7,0x28,0xf7,0xcd,0xd9,0x00,0x3a,0xf0,0x1f,0xb7,0x28
	.byte	0xee,0x3a,0xef,0x1f,0xb7,0x28,0x08,0x01,0x00,0x10,0x3e,0x00,0x32,0xef,0x1f,0xcd
	.byte	0xd9,0x00,0x0a,0xb7,0x20,0x12,0x01,0x00,0x10,0x02,0x32,0xf0,0x1f,0xdd,0x6f,0x3a
	.byte	0xff,0x1f,0x32,0xfe,0x1f,0xc3,0x2f,0x00,0x03,0xfe,0x28,0x20,0x12,0x0a,0x03,0xcd
	.byte	0xd9,0x00,0xcd,0x70,0x01,0xfd,0x36,0x00,0x28,0xfd,0x77,0x01,0xc3,0x41,0x00,0xfe
	.byte	0xff,0x20,0x08,0xdd,0x7d,0xee,0x02,0xdd,0x6f,0x0a,0x03,0xfe,0xfe,0x20,0x03,0xaf
	.byte	0xdd,0x6f,0xcd,0xd9,0x00,0x5f,0x0a,0x03,0xcd,0x70,0x01,0xdd,0x73,0x00,0xdd,0x77
	.byte	0x01,0xcd,0x70,0x01,0xc3,0x41,0x00,0x32,0x00,0x1f,0x3c,0x18,0xfa,0xd9,0x08,0x21
	.byte	0x00,0x18,0x06,0x00,0xcd,0x70,0x01,0xdd,0x36,0x00,0x24,0xdd,0x36,0x01,0xfd,0xcd
	.byte	0x70,0x01,0xdd,0x36,0x00,0x25,0xdd,0x36,0x01,0x02,0xcd,0x70,0x01,0x0e,0x15,0xdd
	.byte	0x36,0x00,0x27,0xdd,0x71,0x01,0x08,0xd9,0xc9,0xd9,0x08,0x3a,0xe0,0x1f,0xb7,0x28
	.byte	0x39,0x06,0x00,0x21,0x00,0x18,0x3e,0x01,0x32,0x01,0x1f,0x3a,0xe1,0x1f,0x32,0xf3
	.byte	0x1f,0x3a,0xe2,0x1f,0x32,0xf4,0x1f,0x3a,0xe3,0x1f,0x32,0xf5,0x1f,0x32,0xf6,0x1f
	.byte	0xaf,0x32,0xe0,0x1f,0xcd,0x70,0x01,0xfd,0x36,0x00,0x2b,0xfd,0x36,0x01,0x80,0xcd
	.byte	0x70,0x01,0xfd,0x36,0x02,0xb6,0xfd,0x36,0x03,0xc0,0x3a,0x01,0x1f,0xb7,0xca,0x6d
	.byte	0x01,0xcd,0x70,0x01,0xfd,0x36,0x00,0x27,0xfd,0xcb,0x00,0x46,0xca,0x28,0x01,0xfd
	.byte	0x71,0x01,0x7e,0xcd,0x70,0x01,0xfd,0x36,0x00,0x2a,0xfd,0x77,0x01,0x2c,0x78,0xad
	.byte	0xe6,0x80,0x28,0x0e,0x3a,0xfd,0x1f,0xb7,0x20,0xfa,0x3c,0x32,0xfd,0x1f,0x7d,0xe6
	.byte	0x80,0x47,0xed,0x5b,0xf3,0x1f,0x1b,0xed,0x53,0xf3,0x1f,0x7b,0xb2,0x20,0x0e,0x32
	.byte	0x01,0x1f,0xcd,0x70,0x01,0xfd,0x36,0x00,0x2b,0xfd,0x36,0x01,0x00,0x08,0xd9,0xc9
	.byte	0xfd,0xcb,0x00,0x7e,0x20,0xfa,0xc9,0x00,0x49,0x54
