	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a1 : struct A

	# var p : int

	# var @t0 : int

	# @t0 = &a1
	LOD R5,R2
	ADD R5,8

	# p = @t0
	STO (R2+24),R5

	# var @t1 : int

	# @t1 = p + 8
	STO (R2+20),R5
	LOD R6,8
	ADD R5,R6

	# *@t1 = 10
	STO (R2+28),R5
	LOD R7,10
	STO (R5),R7

	# var @t2 : int

	# @t2 = p + 8
	LOD R5,(R2+20)
	LOD R6,8
	ADD R5,R6

	# var @t3 : int

	# @t3 = *@t2
	STO (R2+32),R5
	LOD R7,(R5)

	# output @t3
	STO (R2+36),R7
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
