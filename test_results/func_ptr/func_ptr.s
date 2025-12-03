	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# Jump to main
	JMP main

	# label func
func:

	# begin

	# formal a

	# *a = 3
	LOD R5,(R2-4)
	LOD R6,3
	STO (R5),R6

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3

	# label main
main:

	# begin

	# var a : int

	# a = 1
	LOD R5,1

	# output a
	STO (R2+8),R5
	LOD R15,R5
	OTI

	# var @t1 : void

	# var @t0 : int

	# @t0 = &a
	LOD R6,R2
	ADD R6,8

	# actual @t0
	STO (R2+16),R6
	STO (R2+20),R6

	# @t1 = call func
	STO (R2+24),R2
	LOD R4,R1+32
	STO (R2+28),R4
	LOD R2,R2+24
	JMP func
	LOD R5,(R2+12)
	LOD R5,R4

	# output a
	LOD R6,(R2+8)
	LOD R15,R6
	OTI

	# return 0
	STO (R2+12),R5
	LOD R4,0
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
STATIC:
	DBN 0,0
STACK:
