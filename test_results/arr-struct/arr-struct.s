	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# var a : char

	# var b : char

	# var cls : array of struct class

	# var @t0 : int

	# @t0 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t1 : int

	# @t1 = @t0 + 6220
	STO (R2+12464),R5
	LOD R6,6220
	ADD R5,R6

	# *@t1 = 1
	STO (R2+12468),R5
	LOD R7,1
	STO (R5),R7

	# var @t2 : int

	# @t2 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t3 : int

	# @t3 = @t2 + 6220
	STO (R2+12472),R5
	LOD R6,6220
	ADD R5,R6

	# var @t4 : int

	# @t4 = @t3 + 24
	STO (R2+12476),R5
	LOD R7,24
	ADD R5,R7

	# var @t5 : int

	# @t5 = @t4 + 488
	STO (R2+12480),R5
	LOD R8,488
	ADD R5,R8

	# *@t5 = 2
	STO (R2+12484),R5
	LOD R9,2
	STO (R5),R9

	# var @t6 : int

	# @t6 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t7 : int

	# @t7 = @t6 + 6220
	STO (R2+12488),R5
	LOD R6,6220
	ADD R5,R6

	# var @t8 : int

	# @t8 = @t7 + 24
	STO (R2+12492),R5
	LOD R7,24
	ADD R5,R7

	# var @t9 : int

	# @t9 = @t8 + 488
	STO (R2+12496),R5
	LOD R8,488
	ADD R5,R8

	# var @t10 : int

	# @t10 = @t9 + 24
	STO (R2+12500),R5
	ADD R5,R7

	# var @t11 : int

	# @t11 = @t10 + 132
	STO (R2+12504),R5
	LOD R9,132
	ADD R5,R9

	# var @t12 : int

	# @t12 = @t11 + 4
	STO (R2+12508),R5
	LOD R10,4
	ADD R5,R10

	# var @t13 : int

	# @t13 = @t12 + 4
	STO (R2+12512),R5
	ADD R5,R10

	# *@t13 = 'b'
	STO (R2+12516),R5
	LOD R11,98
	STC (R5),R11

	# var @t14 : int

	# @t14 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t15 : int

	# @t15 = @t14 + 6220
	STO (R2+12520),R5
	LOD R6,6220
	ADD R5,R6

	# var @t16 : int

	# @t16 = @t15 + 24
	STO (R2+12524),R5
	LOD R7,24
	ADD R5,R7

	# var @t17 : int

	# @t17 = @t16 + 488
	STO (R2+12528),R5
	LOD R8,488
	ADD R5,R8

	# var @t18 : int

	# @t18 = @t17 + 24
	STO (R2+12532),R5
	ADD R5,R7

	# var @t19 : int

	# @t19 = @t18 + 132
	STO (R2+12536),R5
	LOD R9,132
	ADD R5,R9

	# var @t20 : int

	# @t20 = @t19 + 4
	STO (R2+12540),R5
	LOD R10,4
	ADD R5,R10

	# *@t20 = 'a'
	STO (R2+12544),R5
	LOD R11,97
	STC (R5),R11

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

	# var @t21 : int

	# @t21 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t22 : int

	# @t22 = @t21 + 6220
	STO (R2+12548),R5
	LOD R6,6220
	ADD R5,R6

	# var @t23 : int

	# @t23 = *@t22
	STO (R2+12552),R5
	LOD R7,(R5)

	# i = @t23
	STO (R2+12556),R7

	# var @t24 : int

	# @t24 = &cls
	LOD R8,R2
	ADD R8,24

	# var @t25 : int

	# @t25 = @t24 + 6220
	STO (R2+12560),R8
	ADD R8,R6

	# var @t26 : int

	# @t26 = @t25 + 24
	STO (R2+12564),R8
	LOD R9,24
	ADD R8,R9

	# var @t27 : int

	# @t27 = @t26 + 488
	STO (R2+12568),R8
	LOD R10,488
	ADD R8,R10

	# var @t28 : int

	# @t28 = *@t27
	STO (R2+12572),R8
	LOD R11,(R8)

	# j = @t28
	STO (R2+12576),R11

	# var @t29 : int

	# @t29 = &cls
	LOD R12,R2
	ADD R12,24

	# var @t30 : int

	# @t30 = @t29 + 6220
	STO (R2+12580),R12
	ADD R12,R6

	# var @t31 : int

	# @t31 = @t30 + 24
	STO (R2+12584),R12
	ADD R12,R9

	# var @t32 : int

	# @t32 = @t31 + 488
	STO (R2+12588),R12
	ADD R12,R10

	# var @t33 : int

	# @t33 = @t32 + 24
	STO (R2+12592),R12
	ADD R12,R9

	# var @t34 : int

	# @t34 = @t33 + 132
	STO (R2+12596),R12
	LOD R13,132
	ADD R12,R13

	# var @t35 : int

	# @t35 = @t34 + 4
	STO (R2+12600),R12
	LOD R14,4
	ADD R12,R14

	# var @t36 : char

	# @t36 = *@t35
	STO (R2+12604),R12
	LDC R15,(R12)

	# a = @t36
	STO (R2+12608),R15

	# var @t37 : int

	# @t37 = &cls
	LOD R5,R2
	ADD R5,24

	# var @t38 : int

	# @t38 = @t37 + 6220
	STO (R2+12612),R5
	ADD R5,R6

	# var @t39 : int

	# @t39 = @t38 + 24
	STO (R2+12616),R5
	ADD R5,R9

	# var @t40 : int

	# @t40 = @t39 + 488
	STO (R2+12620),R5
	ADD R5,R10

	# var @t41 : int

	# @t41 = @t40 + 24
	STO (R2+12624),R5
	ADD R5,R9

	# var @t42 : int

	# @t42 = @t41 + 132
	STO (R2+12628),R5
	ADD R5,R13

	# var @t43 : int

	# @t43 = @t42 + 4
	STO (R2+12632),R5
	ADD R5,R14

	# var @t44 : int

	# @t44 = @t43 + 4
	STO (R2+12636),R5
	ADD R5,R14

	# var @t45 : char

	# @t45 = *@t44
	STO (R2+12640),R5
	LDC R6,(R5)

	# b = @t45
	STO (R2+12644),R6

	# ifz 0 goto L3
	STO (R2+20),R6
	STO (R2+8),R7
	STO (R2+12),R11
	STO (R2+16),R15
	LOD R5,0
	TST R5
	JEZ L3

	# output L1
	LOD R5,L1
	LOD R15,R5
	OTS

	# label L3
L3:

	# output i
	LOD R5,(R2+8)
	LOD R15,R5
	OTI

	# output j
	LOD R6,(R2+12)
	LOD R15,R6
	OTI

	# output a
	LOD R7,(R2+16)
	LOD R15,R7
	OTC

	# output b
	LOD R8,(R2+20)
	LOD R15,R8
	OTC

	# output L1
	LOD R9,L1
	LOD R15,R9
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
