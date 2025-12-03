	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# var arr1 : array of int

	# var arr2 : array of int

	# var arr3 : array of int

	# input i
	LOD R5,(R2+8)
	ITI
	LOD R5,R15

	# var @t0 : int

	# @t0 = &arr1
	LOD R6,R2
	ADD R6,16

	# var @t1 : int

	# @t1 = @t0 + 24
	STO (R2+24856),R6
	LOD R7,24
	ADD R6,R7

	# *@t1 = i
	STO (R2+24860),R6
	STO (R2+8),R5
	STO (R6),R5

	# var @t6 : int

	# @t6 = &arr2
	LOD R5,R2
	ADD R5,56

	# var @t7 : int

	# @t7 = @t6 + 504
	STO (R2+24864),R5
	LOD R6,504
	ADD R5,R6

	# var @t2 : int

	# @t2 = &arr1
	LOD R7,R2
	ADD R7,16

	# var @t3 : int

	# @t3 = @t2 + 24
	STO (R2+24872),R7
	LOD R8,24
	ADD R7,R8

	# var @t4 : int

	# @t4 = *@t3
	STO (R2+24876),R7
	LOD R9,(R7)

	# var @t5 : int

	# @t5 = @t4 + 6
	STO (R2+24880),R9
	LOD R10,6
	ADD R9,R10

	# *@t7 = @t5
	STO (R2+24868),R5
	STO (R2+24884),R9
	STO (R5),R9

	# var @t12 : int

	# @t12 = &arr3
	LOD R5,R2
	ADD R5,856

	# var @t13 : int

	# @t13 = @t12 + 15144
	STO (R2+24888),R5
	LOD R6,15144
	ADD R5,R6

	# var @t8 : int

	# @t8 = &arr2
	LOD R7,R2
	ADD R7,56

	# var @t9 : int

	# @t9 = @t8 + 504
	STO (R2+24896),R7
	LOD R8,504
	ADD R7,R8

	# var @t10 : int

	# @t10 = *@t9
	STO (R2+24900),R7
	LOD R9,(R7)

	# var @t11 : int

	# @t11 = @t10 + 6
	STO (R2+24904),R9
	LOD R10,6
	ADD R9,R10

	# *@t13 = @t11
	STO (R2+24892),R5
	STO (R2+24908),R9
	STO (R5),R9

	# ifz 0 goto L2
	LOD R5,0
	TST R5
	JEZ L2

	# output L1
	LOD R6,L1
	LOD R15,R6
	OTS

	# label L2
L2:

	# var @t14 : int

	# @t14 = &arr3
	LOD R5,R2
	ADD R5,856

	# var @t15 : int

	# @t15 = @t14 + 15144
	STO (R2+24912),R5
	LOD R6,15144
	ADD R5,R6

	# var @t16 : int

	# @t16 = *@t15
	STO (R2+24916),R5
	LOD R7,(R5)

	# j = @t16
	STO (R2+24920),R7

	# output j
	STO (R2+12),R7
	LOD R15,R7
	OTI

	# output L1
	LOD R8,L1
	LOD R15,R8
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
