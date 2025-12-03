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

	# var c1 : struct class

	# var @t0 : int

	# @t0 = &c1
	LOD R5,R2
	ADD R5,24

	# *@t0 = 1
	STO (R2+8908),R5
	LOD R6,1
	STO (R5),R6

	# var @t1 : int

	# @t1 = &c1
	LOD R5,R2
	ADD R5,24

	# var @t2 : int

	# @t2 = @t1 + 44
	STO (R2+8912),R5
	LOD R6,44
	ADD R5,R6

	# var @t3 : int

	# @t3 = @t2 + 1768
	STO (R2+8916),R5
	LOD R7,1768
	ADD R5,R7

	# *@t3 = 2
	STO (R2+8920),R5
	LOD R8,2
	STO (R5),R8

	# var @t4 : int

	# @t4 = &c1
	LOD R5,R2
	ADD R5,24

	# var @t5 : int

	# @t5 = @t4 + 44
	STO (R2+8924),R5
	LOD R6,44
	ADD R5,R6

	# var @t6 : int

	# @t6 = @t5 + 1768
	STO (R2+8928),R5
	LOD R7,1768
	ADD R5,R7

	# var @t7 : int

	# @t7 = @t6 + 44
	STO (R2+8932),R5
	ADD R5,R6

	# var @t8 : int

	# @t8 = @t7 + 252
	STO (R2+8936),R5
	LOD R8,252
	ADD R5,R8

	# var @t9 : int

	# @t9 = @t8 + 4
	STO (R2+8940),R5
	LOD R9,4
	ADD R5,R9

	# var @t10 : int

	# @t10 = @t9 + 4
	STO (R2+8944),R5
	ADD R5,R9

	# *@t10 = 'b'
	STO (R2+8948),R5
	LOD R10,98
	STC (R5),R10

	# var @t11 : int

	# @t11 = &c1
	LOD R5,R2
	ADD R5,24

	# var @t12 : int

	# @t12 = @t11 + 44
	STO (R2+8952),R5
	LOD R6,44
	ADD R5,R6

	# var @t13 : int

	# @t13 = @t12 + 1768
	STO (R2+8956),R5
	LOD R7,1768
	ADD R5,R7

	# var @t14 : int

	# @t14 = @t13 + 44
	STO (R2+8960),R5
	ADD R5,R6

	# var @t15 : int

	# @t15 = @t14 + 252
	STO (R2+8964),R5
	LOD R8,252
	ADD R5,R8

	# var @t16 : int

	# @t16 = @t15 + 4
	STO (R2+8968),R5
	LOD R9,4
	ADD R5,R9

	# *@t16 = 'a'
	STO (R2+8972),R5
	LOD R10,97
	STC (R5),R10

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

	# var @t17 : int

	# @t17 = &c1
	LOD R5,R2
	ADD R5,24

	# var @t18 : int

	# @t18 = *@t17
	STO (R2+8976),R5
	LOD R6,(R5)

	# i = @t18
	STO (R2+8980),R6

	# var @t19 : int

	# @t19 = &c1
	LOD R7,R2
	ADD R7,24

	# var @t20 : int

	# @t20 = @t19 + 44
	STO (R2+8984),R7
	LOD R8,44
	ADD R7,R8

	# var @t21 : int

	# @t21 = @t20 + 1768
	STO (R2+8988),R7
	LOD R9,1768
	ADD R7,R9

	# var @t22 : int

	# @t22 = *@t21
	STO (R2+8992),R7
	LOD R10,(R7)

	# j = @t22
	STO (R2+8996),R10

	# var @t23 : int

	# @t23 = &c1
	LOD R11,R2
	ADD R11,24

	# var @t24 : int

	# @t24 = @t23 + 44
	STO (R2+9000),R11
	ADD R11,R8

	# var @t25 : int

	# @t25 = @t24 + 1768
	STO (R2+9004),R11
	ADD R11,R9

	# var @t26 : int

	# @t26 = @t25 + 44
	STO (R2+9008),R11
	ADD R11,R8

	# var @t27 : int

	# @t27 = @t26 + 252
	STO (R2+9012),R11
	LOD R12,252
	ADD R11,R12

	# var @t28 : int

	# @t28 = @t27 + 4
	STO (R2+9016),R11
	LOD R13,4
	ADD R11,R13

	# var @t29 : char

	# @t29 = *@t28
	STO (R2+9020),R11
	LDC R14,(R11)

	# a = @t29
	STO (R2+9024),R14

	# var @t30 : int

	# @t30 = &c1
	LOD R15,R2
	ADD R15,24

	# var @t31 : int

	# @t31 = @t30 + 44
	STO (R2+9028),R15
	ADD R15,R8

	# var @t32 : int

	# @t32 = @t31 + 1768
	STO (R2+9032),R15
	ADD R15,R9

	# var @t33 : int

	# @t33 = @t32 + 44
	STO (R2+9036),R15
	ADD R15,R8

	# var @t34 : int

	# @t34 = @t33 + 252
	STO (R2+9040),R15
	ADD R15,R12

	# var @t35 : int

	# @t35 = @t34 + 4
	STO (R2+9044),R15
	ADD R15,R13

	# var @t36 : int

	# @t36 = @t35 + 4
	STO (R2+9048),R15
	ADD R15,R13

	# var @t37 : char

	# @t37 = *@t36
	STO (R2+9052),R15
	LDC R5,(R15)

	# b = @t37
	STO (R2+9056),R5

	# ifz 0 goto L3
	STO (R2+20),R5
	STO (R2+8),R6
	STO (R2+12),R10
	STO (R2+16),R14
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
