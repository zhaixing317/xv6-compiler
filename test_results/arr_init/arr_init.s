	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var arr : array of int

	# var @t0 : int

	# @t0 = &arr
	LOD R5,R2
	ADD R5,8

	# var @t1 : int

	# @t1 = @t0 + 0
	STO (R2+28),R5
	LOD R6,0
	ADD R5,R6

	# *@t1 = 1
	STO (R2+32),R5
	LOD R7,1
	STO (R5),R7

	# var @t2 : int

	# @t2 = @t0 + 4
	LOD R5,(R2+28)
	LOD R6,4
	ADD R5,R6

	# *@t2 = 2
	STO (R2+36),R5
	LOD R7,2
	STO (R5),R7

	# var @t3 : int

	# @t3 = 3 + 9
	LOD R5,3
	LOD R6,9
	ADD R5,R6

	# var @t4 : int

	# @t4 = @t0 + 8
	LOD R7,(R2+28)
	LOD R8,8
	ADD R7,R8

	# *@t4 = @t3
	STO (R2+44),R7
	STO (R2+40),R5
	STO (R7),R5

	# var @t5 : int

	# @t5 = &arr
	LOD R5,R2
	ADD R5,8

	# var @t6 : int

	# @t6 = @t5 + 8
	STO (R2+48),R5
	LOD R6,8
	ADD R5,R6

	# var @t7 : int

	# @t7 = *@t6
	STO (R2+52),R5
	LOD R7,(R5)

	# output @t7
	STO (R2+56),R7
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
