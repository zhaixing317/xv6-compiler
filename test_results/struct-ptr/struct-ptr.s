	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# var pi : int

	# var a : char

	# var b : char

	# var pc : int

	# var c1 : struct class

	# var @t1 : int

	# @t1 = &c1
	LOD R5,R2
	ADD R5,32

	# var @t2 : int

	# @t2 = @t1 + 44
	STO (R2+8916),R5
	LOD R6,44
	ADD R5,R6

	# var @t3 : int

	# @t3 = @t2 + 1768
	STO (R2+8920),R5
	LOD R7,1768
	ADD R5,R7

	# var @t4 : int

	# @t4 = @t3 + 44
	STO (R2+8924),R5
	ADD R5,R6

	# var @t5 : int

	# @t5 = @t4 + 252
	STO (R2+8928),R5
	LOD R8,252
	ADD R5,R8

	# var @t0 : int

	# @t0 = &c1
	LOD R9,R2
	ADD R9,32

	# *@t5 = @t0
	STO (R2+8932),R5
	STO (R2+8936),R9
	STO (R5),R9

	# var @t6 : int

	# @t6 = &c1
	LOD R5,R2
	ADD R5,32

	# var @t7 : int

	# @t7 = @t6 + 44
	STO (R2+8940),R5
	LOD R6,44
	ADD R5,R6

	# var @t8 : int

	# @t8 = @t7 + 1768
	STO (R2+8944),R5
	LOD R7,1768
	ADD R5,R7

	# var @t9 : int

	# @t9 = @t8 + 44
	STO (R2+8948),R5
	ADD R5,R6

	# var @t10 : int

	# @t10 = @t9 + 252
	STO (R2+8952),R5
	LOD R8,252
	ADD R5,R8

	# var @t11 : int

	# @t11 = *@t10
	STO (R2+8956),R5
	LOD R9,(R5)

	# pi = @t11
	STO (R2+8960),R9

	# *pi = 999
	STO (R2+16),R9
	LOD R10,999
	STO (R9),R10

	# var @t12 : int

	# @t12 = &c1
	LOD R5,R2
	ADD R5,32

	# var @t13 : int

	# @t13 = *@t12
	STO (R2+8964),R5
	LOD R6,(R5)

	# i = @t13
	STO (R2+8968),R6

	# output i
	STO (R2+8),R6
	LOD R15,R6
	OTI

	# output L1
	LOD R7,L1
	LOD R15,R7
	OTS

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L1:
	DBS 10,0
STATIC:
	DBN 0,0
STACK:
