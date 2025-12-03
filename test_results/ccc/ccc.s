	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# var a1 : struct A

	# label main
main:

	# begin

	# var p : int

	# var @t0 : int

	# @t0 = &a1
	LOD R5,STATIC
	ADD R5,0

	# p = @t0
	STO (R2+12),R5

	# var @t1 : int

	# @t1 = 3 * 4
	LOD R6,3
	LOD R7,4
	MUL R6,R7

	# var @t2 : int

	# @t2 = p + @t1
	STO (R2+8),R5
	STO (R2+16),R6
	ADD R5,R6

	# *@t2 = 'c'
	STO (R2+20),R5
	LOD R8,99
	STC (R5),R8

	# var @t3 : int

	# @t3 = &a1
	LOD R5,STATIC
	ADD R5,0

	# var @t4 : int

	# @t4 = @t3 + 8
	STO (R2+24),R5
	LOD R6,8
	ADD R5,R6

	# var @t5 : int

	# @t5 = @t4 + 4
	STO (R2+28),R5
	LOD R7,4
	ADD R5,R7

	# var @t6 : char

	# @t6 = *@t5
	STO (R2+32),R5
	LDC R8,(R5)

	# output @t6
	STO (R2+36),R8
	LOD R15,R8
	OTC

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
	DBN 0,16
STACK:
