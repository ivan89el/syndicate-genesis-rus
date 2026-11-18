; Hardware addresses and sound driver offsets, included by every asm module.
	.include	"ram.inc"

; Z80 control and memory
Z80_RAM = 0xa00000		; Z80 RAM as seen from the 68000
Z80_FM_BUF = 0xa01000		; FM register list buffer (pairs: register, value; 0xff = switch to port 1)
Z80_BUSREQ = 0xa11100		; write 0x100 = request bus, 0 = release; bit 8 reads 0 when granted
Z80_RESET = 0xa11200		; write 0x100 = release reset
PSG_PORT = 0xc00011		; SN76489 data port

; 68000 <-> Z80 mailbox in Z80 RAM (Z80 driver side: z80_driver in func_00C8A4.s)
ZMB_READY = 0xa01f00		; 0x42 ('B') once the Z80 driver is running
ZMB_STREAM_PLAYING = 0xa01f01	; set by the Z80 while a stream plays
ZMB_STREAM_ON = 0xa01fe0	; 1 = stream start request / stream running
ZMB_STREAM_LEN_LO = 0xa01fe1	; stream length in bytes - 1
ZMB_STREAM_LEN_HI = 0xa01fe2
ZMB_REPLAY = 0xa01fef		; set with ZMB_FM_FULL when a track is loaded
ZMB_FM_FULL = 0xa01ff0		; 1 = Z80_FM_BUF holds a list the Z80 has not written yet
ZMB_STREAM_CNT_LO = 0xa01ff3	; Z80 stream byte counter (0xff 0xff while the stream loops)
ZMB_STREAM_CNT_HI = 0xa01ff4
ZMB_FEED_LOCK = 0xa01ffd	; 1 while the 68000 copies a stream block

; sound driver state, a6 = _snd_state (the pointer stored just before snd_jump_table)
drv_effect = 0x00		; effect of the note cell being processed
drv_music_on = 0x01
drv_speed = 0x02		; ticks per row
drv_tick = 0x04			; ticks left in the current row
drv_order_pos = 0x06		; byte offset into the order list
drv_rows_left = 0x08		; rows left in the current pattern
drv_row_ptr = 0x0a		; next row (6 channels x 4 bytes)
drv_patterns = 0x0e		; pattern data (64 rows x 24 bytes per pattern)
drv_order = 0x12		; order list (words, negative = loop to start)
drv_voices = 0x16		; FM voice table (26 bytes per voice)
drv_fm_chan = 0x1a		; 6 FM channel records (FMC_SIZE bytes)
drv_row_read = 0x92		; 1 = a row was fetched this tick, play it next tick
drv_saved_order = 0x94		; drv_order saved by snd_music_push (0 = nothing saved)
drv_saved_pos = 0x98		; drv_order_pos saved with it
drv_sfx_prio = 0x9a		; 4 PSG channels: priority of the running effect (0 = free), +4: effect number
drv_psg_chan = 0xa2		; 4 PSG channel records (PSGC_SIZE bytes)
drv_stream_len = 0xc6		; bytes of stream data still to send
drv_stream_src = 0xc8		; next stream byte
drv_stream_dst = 0xcc		; Z80 ring buffer write pointer (bit 7 of the low byte flips per block)
drv_stream_loop = 0xd0		; loop start of the stream data
drv_stream_loop_len = 0xd4	; length to replay after the end (0 = no loop)
drv_stream_prio = 0xd6		; priority of the playing sample (0 = none)
drv_fade = 0xd7			; 1 = music stop in progress
drv_track_req = 0xd8		; 1 = load drv_track at the next frame update
drv_track = 0xde			; track data to load (0xdeaddead = none)
drv_fade_count = 0xe2		; frames until the stop keys off every channel
drv_fm_wptr = 0xda		; end of the last list copied into Z80_FM_BUF
drv_busy = 0xe3			; 1 while a driver entry is running (frame update is deferred)
drv_fm_on = 0xe4		; 1 = send FM register lists
drv_stream_req = 0xe5		; 1 = start the stream at the next frame update
drv_update_deferred = 0xe6
drv_track_delay = 0xe7		; frames to wait before loading drv_track
drv_fm_list = 0xe8		; FM register list built this frame

; FM channel record (a3)
FMC_SIZE = 0x14
fmc_freq = 0x00			; block << 11 | F-number
fmc_slide = 0x02		; pitch slide per tick
fmc_target = 0x04		; tone portamento target
fmc_vib_depth = 0x06
fmc_vib_len = 0x07
fmc_vib_count = 0x08
fmc_tl = 0x09			; total level of the 4 operators
fmc_vol_slide = 0x0d
fmc_algo = 0x0e
fmc_saved_freq = 0x10		; 0xffff = restore fmc_freq at the next tick
fmc_voice = 0x12
fmc_vol = 0x13

; PSG channel record (a2)
PSGC_SIZE = 0x24
psgc_ptr = 0x00			; effect script
psgc_tone = 0x04		; 3 tone words (per PSG voice)
psgc_vol = 0x0a			; 4 volume bytes
psgc_wait = 0x0e
psgc_loop_count = 0x0f		; 3 loop counters
psgc_loop_ptr = 0x12		; 3 loop addresses
psgc_transpose = 0x1e
psgc_restart = 0x20
