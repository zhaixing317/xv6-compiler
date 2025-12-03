	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a : array of int

	# var i : int

	# i = 1
	LOD R5,1

	# var @t0 : int

	# @t0 = &a
	LOD R6,R2
	ADD R6,8

	# var @t1 : int

	# @t1 = i * 4
	STO (R2+28),R5
	LOD R7,4
	MUL R5,R7

	# var @t2 : int

	# @t2 = @t0 + @t1
	STO (R2+32),R6
	STO (R2+36),R5
	ADD R6,R5

	# *@t2 = 10
	STO (R2+40),R6
	LOD R8,10
	STO (R6),R8

	# var @t3 : int

	# @t3 = &a
	LOD R5,R2
	ADD R5,8

	# var @t4 : int

	# @t4 = @t3 + 4
	STO (R2+44),R5
	LOD R6,4
	ADD R5,R6

	# var @t5 : int

	# @t5 = *@t4
	STO (R2+48),R5
	LOD R7,(R5)

	# output @t5
	STO (R2+52),R7
	LOD R15,R7
	OTI

	# return 0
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
