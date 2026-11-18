	.include	"hw.inc"
	.text
; 68000 vectors: initial stack (_exit_sp), reset, exceptions (exception_rte), HBlank (28), VBlank (30).
; Vectors 12-23 and 48-63 point into the header padding at 0x168 (unused_vector).
	.long	_exit_sp		; 0
	.long	reset		; 1
	.long	exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte		; 2-11
	.long	unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector		; 12-23
	.long	exception_rte,exception_rte,exception_rte,exception_rte		; 24-27
	.long	hblank_vector		; 28
	.long	exception_rte		; 29
	.long	vblank_vector		; 30
	.long	exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte,exception_rte		; 31-47
	.long	unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector,unused_vector		; 48-63
; Cartridge header
	.ascii	"SEGA GENESIS    "	; system
	.ascii	"(C)T-50 1994.OCT"	; copyright
	.ascii	"Syndicate                                       "	; domestic name
	.ascii	"Syndicate               "	; overseas name
unused_vector:
	.ascii	"                        "
	.ascii	"GM T-50906 -00"	; serial
	.word	0xcdc8		; checksum
	.ascii	"J               "	; I/O support
	.long	0x00000000,0x001fffff	; ROM start, end
	.long	0x00ff0000,0x00ffffff	; RAM start, end
	.ascii	"                                                                "
	.ascii	"JUE             "	; regions
