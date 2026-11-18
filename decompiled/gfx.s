	.include	"hw.inc"
	.text
	.globl	_NopSaveRestore
	.globl	_TouchWord
	.globl	_ClearPlaneBuf
	.globl	_FillPlaneBuf
	.globl	_UploadPlane
	.globl	_ApplyPalettes
	.globl	_UploadPalette
	.globl	_BlankDisplay
	.globl	_FadeIn
	.globl	_FadeOut
	.globl	_FlushDma
	.globl	_BeginSprites
	.globl	_EndSprites
	.globl	_TextAt
	.globl	_TextColor
	.globl	_TextFlags
	.globl	_PrintAt
	.globl	_Print
	.globl	_PrintWrap
	.globl	_PrintVertical
	.globl	_PutChar
	.globl	_TextCursor
	.globl	_FillRect
	.globl	_Unpack
	.globl	_UnpackToBuffer
; _NopSaveRestore (00505C): C: NopSaveRestore(): does nothing.
_NopSaveRestore:
	movem.l	d3-d7/a2-a6,-(a7)
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _TouchWord (005066): C: TouchWord(p): reads the word at p and discards it (unused).
_TouchWord:
	movea.l	0x4(a7),a0
	tst.w	(a0)
	rts
	.byte	0x4e,0x75
; _ClearPlaneBuf (005070): C: ClearPlaneBuf(buf) -> clear_plane_buf.
_ClearPlaneBuf:
	move.w	0x4(a7),d0
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	clear_plane_buf
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _FillPlaneBuf (005082): C: FillPlaneBuf(buf, tile) -> fill_plane_buf (unused).
_FillPlaneBuf:
	movem.w	0x4(a7),d0-d1
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	fill_plane_buf
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _UploadPlane (005096): C: UploadPlane(buf) -> upload_plane.
_UploadPlane:
	move.w	0x4(a7),d0
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	upload_plane
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _ApplyPalettes (0050A8): C: ApplyPalettes() -> apply_palettes.
_ApplyPalettes:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	apply_palettes
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _UploadPalette (0050B6): C: UploadPalette() -> upload_palette.
_UploadPalette:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	upload_palette
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _BlankDisplay (0050C4): C: BlankDisplay() -> blank_display (unused).
_BlankDisplay:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	blank_display
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _FadeIn (0050D2): C: FadeIn() -> fade_in.
_FadeIn:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	fade_in
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _FadeOut (0050E0): C: FadeOut() -> fade_out.
_FadeOut:
	movem.l	d3-d7/a2-a6,-(a7)
	bsr.w	fade_out
	movem.l	(a7)+,d3-d7/a2-a6
	rts
; _FlushDma (0050EE): C: FlushDma() -> flush_dma. Followed by two unreachable wrappers (move.w 4(a7),d0;
; bra.w) whose targets 0x4392 and 0x43A4 are mid-instruction: left over from an earlier build.
_FlushDma:
	movem.l	d3/a2-a3,-(a7)
	bsr.w	flush_dma
	movem.l	(a7)+,d3/a2-a3
	rts
	.byte	0x30,0x2f,0x00,0x04,0x60,0x00,0xf2,0x94,0x30,0x2f,0x00,0x04,0x60,0x00,0xf2,0x9e
; _BeginSprites (00510C): C: BeginSprites() -> begin_sprites.
_BeginSprites:
	move.l	d3,-(a7)
	move.l	d4,-(a7)
	bsr.w	begin_sprites
	move.l	(a7)+,d4
	move.l	(a7)+,d3
	rts
; _EndSprites (00511A): C: EndSprites() -> end_sprites.
_EndSprites:
	move.l	a2,-(a7)
	bsr.w	end_sprites
	movea.l	(a7)+,a2
	rts
; _TextAt (005124): C: TextAt(x, row) -> text_at.
_TextAt:
	movem.w	0x4(a7),d0-d1
	bra.w	text_at
; _TextColor (00512E): C: TextColor(font, colour) -> text_color.
_TextColor:
	move.w	0x4(a7),d0
	lea	font_table(pc),a0
	move.l	a2,-(a7)
	movea.l	0(a0,d0.w),a2
	move.b	0xb(a7),d0
	bsr.w	text_color
	movea.l	(a7)+,a2
	rts
; _TextFlags (005148): C: TextFlags(font, flags) -> text_flags.
_TextFlags:
	move.w	0x4(a7),d0
	lea	font_table(pc),a0
	move.l	a2,-(a7)
	movea.l	0(a0,d0.w),a2
	move.b	0xb(a7),d0
	bsr.w	text_flags
	movea.l	(a7)+,a2
	rts
; _PrintAt (005162): C: PrintAt(x, y, font, s): fonts below 0x20 use cell positions (text_at), the
; bitmap font pixels (text_cursor).
_PrintAt:
	movem.w	0x4(a7),d0-d1
	cmpi.w	#0x20,0x8(a7)
	bcc.s	L_005176
	bsr.w	text_at
	bra.s	L_00517A
L_005176:
	bsr.w	text_cursor
L_00517A:
	move.w	0x8(a7),d0
	movea.l	0xa(a7),a0
	movem.l	a2-a3,-(a7)
	bsr.w	print
	movem.l	(a7)+,a2-a3
	rts
; _Print (005190): C: Print(font, s) -> print.
_Print:
	move.w	0x4(a7),d0
	movea.l	0x6(a7),a0
	movem.l	a2-a3,-(a7)
	bsr.w	print
	movem.l	(a7)+,a2-a3
	rts
; _PrintWrap (0051A6): C: PrintWrap(font, s, width) -> print_wrap; returns the rest of s.
_PrintWrap:
	move.w	0x4(a7),d0
	movea.l	0x6(a7),a0
	move.w	0xa(a7),d1
	movem.l	a2-a4,-(a7)
	bsr.w	print_wrap
	movem.l	(a7)+,a2-a4
	rts
; _PrintVertical (0051C0): C: PrintVertical(x, y, font, s): like PrintAt, one character per line
; (unused).
_PrintVertical:
	movem.w	0x4(a7),d0-d1
	cmpi.w	#0x20,0x8(a7)
	bcc.s	L_0051D4
	bsr.w	text_at
	bra.s	L_0051D8
L_0051D4:
	bsr.w	text_cursor
L_0051D8:
	move.w	0x8(a7),d0
	movea.l	0xa(a7),a0
	movem.l	a2-a3,-(a7)
	lea	font_table(pc),a2
	movem.l	0(a2,d0.w),a2-a3
L_0051EE:
	move.b	(a0)+,d0
	beq.s	L_0051FC
	ext.w	d0
	jsr	(a3)
	moveq	#0xd,d0
	jsr	(a3)
	bra.s	L_0051EE
L_0051FC:
	movem.l	(a7)+,a2-a3
	rts
; _PutChar (005202): C: PutChar(font, c): the font's character routine.
_PutChar:
	move.w	0x4(a7),d0
	lea	font_table(pc),a0
	move.l	a2,-(a7)
	movea.l	0(a0,d0.w),a2
	movea.l	0x4(a0,d0.w),a0
	move.b	0xb(a7),d0
	ext.w	d0
	jsr	(a0)
	movea.l	(a7)+,a2
	rts
; _TextCursor (005220): C: TextCursor(x, y) -> text_cursor.
_TextCursor:
	movem.w	0x4(a7),d0-d1
	bra.w	text_cursor
; _FillRect (00522A): C: FillRect(x, row, w, h, tile) -> fill_rect.
_FillRect:
	movem.w	d3-d4,-(a7)
	movem.w	0x8(a7),d0-d4
	bsr.w	fill_rect
	movem.w	(a7)+,d3-d4
	rts
; _Unpack (00523E): C: Unpack(src, len, dst) -> unpack; returns the unpacked size.
_Unpack:
	movem.l	d3/a2-a3,-(a7)
	movea.l	0x10(a7),a1
	move.l	0x14(a7),d0
	movea.l	0x18(a7),a2
	bsr.w	unpack
	move.l	a2,d0
	sub.l	0x18(a7),d0
	movem.l	(a7)+,d3/a2-a3
	rts
; _UnpackToBuffer (00525E): C: UnpackToBuffer(src, len) -> unpack into _tile_buf; returns _tile_buf.
_UnpackToBuffer:
	movem.l	d3/a2-a3,-(a7)
	movea.l	0x10(a7),a1
	move.l	0x14(a7),d0
	lea	_tile_buf.l,a2
	bsr.w	unpack
	move.l	#_tile_buf,d0
	movem.l	(a7)+,d3/a2-a3
	rts
