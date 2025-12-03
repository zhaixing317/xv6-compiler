	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a1 : array of struct A

	# var index : int

	# index = 0
	LOD R5,0

	# var @t0 : int

	# @t0 = &a1
	LOD R6,R2
	ADD R6,8

	# var @t1 : int

	# @t1 = index * 100
	STO (R2+208),R5
	LOD R7,100
	MUL R5,R7

	# var @t2 : int

	# @t2 = @t0 + @t1
	STO (R2+212),R6
	STO (R2+216),R5
	ADD R6,R5

	# *@t2 = 1
	STO (R2+220),R6
	LOD R8,1
	STO (R6),R8

	# var @t3 : int

	# @t3 = &a1
	LOD R5,R2
	ADD R5,8

	# var @t4 : int

	# @t4 = index * 100
	LOD R6,(R2+208)
	LOD R7,100
	MUL R6,R7

	# var @t5 : int

	# @t5 = @t3 + @t4
	STO (R2+224),R5
	STO (R2+228),R6
	ADD R5,R6

	# var @t6 : int

	# @t6 = *@t5
	STO (R2+232),R5
	LOD R8,(R5)

	# output @t6
	STO (R2+236),R8
	LOD R15,R8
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
