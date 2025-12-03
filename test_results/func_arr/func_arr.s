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

	# var @t0 : int

	# @t0 = 0 * 4
	LOD R5,0
	LOD R6,4
	MUL R5,R6

	# var @t1 : int

	# @t1 = a + @t0
	LOD R7,(R2-4)
	STO (R2+8),R5
	ADD R7,R5

	# *@t1 = 3
	STO (R2+12),R7
	LOD R8,3
	STO (R7),R8

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3

	# label main
main:

	# begin

	# var a : array of int

	# var @t2 : int

	# @t2 = &a
	LOD R5,R2
	ADD R5,8

	# *@t2 = 1
	STO (R2+28),R5
	LOD R6,1
	STO (R5),R6

	# var @t3 : int

	# @t3 = &a
	LOD R5,R2
	ADD R5,8

	# var @t4 : int

	# @t4 = *@t3
	STO (R2+32),R5
	LOD R6,(R5)

	# output @t4
	STO (R2+36),R6
	LOD R15,R6
	OTI

	# var @t6 : void

	# var @t5 : int

	# @t5 = &a
	LOD R7,R2
	ADD R7,8

	# actual @t5
	STO (R2+44),R7
	STO (R2+48),R7

	# @t6 = call func
	STO (R2+52),R2
	LOD R4,R1+32
	STO (R2+56),R4
	LOD R2,R2+52
	JMP func
	LOD R5,(R2+40)
	LOD R5,R4

	# var @t7 : int

	# @t7 = &a
	LOD R6,R2
	ADD R6,8

	# var @t8 : int

	# @t8 = *@t7
	STO (R2+48),R6
	LOD R7,(R6)

	# output @t8
	STO (R2+52),R7
	LOD R15,R7
	OTI

	# return 0
	STO (R2+40),R5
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
