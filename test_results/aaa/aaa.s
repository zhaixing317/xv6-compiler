	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a1 : array of struct A

	# var i : int

	# i = 0
	LOD R5,0

	# var j : int

	# j = 2
	LOD R6,2

	# var k : int

	# k = 3
	LOD R7,3

	# var @t0 : int

	# @t0 = &a1
	LOD R8,R2
	ADD R8,8

	# var @t1 : int

	# @t1 = @t0 + 4
	STO (R2+220),R8
	LOD R9,4
	ADD R8,R9

	# var @t2 : int

	# @t2 = @t1 + 52
	STO (R2+224),R8
	LOD R10,52
	ADD R8,R10

	# *@t2 = 'z'
	STO (R2+228),R8
	LOD R11,122
	STC (R8),R11
	STO (R2+208),R5
	STO (R2+212),R6
	STO (R2+216),R7

	# var @t3 : int

	# @t3 = &a1
	LOD R5,R2
	ADD R5,8

	# var @t4 : int

	# @t4 = @t3 + 4
	STO (R2+232),R5
	LOD R6,4
	ADD R5,R6

	# var @t5 : int

	# @t5 = @t4 + 52
	STO (R2+236),R5
	LOD R7,52
	ADD R5,R7

	# var @t6 : char

	# @t6 = *@t5
	STO (R2+240),R5
	LDC R8,(R5)

	# output @t6
	STO (R2+244),R8
	LOD R15,R8
	OTC

	# var p : int

	# var @t7 : int

	# @t7 = &a1
	LOD R9,R2
	ADD R9,8

	# var @t8 : int

	# @t8 = i * 100
	LOD R10,(R2+208)
	LOD R11,100
	MUL R10,R11

	# var @t9 : int

	# @t9 = @t7 + @t8
	STO (R2+252),R9
	STO (R2+256),R10
	ADD R9,R10

	# var @t10 : int

	# @t10 = @t9 + 4
	STO (R2+260),R9
	ADD R9,R6

	# var @t11 : int

	# @t11 = j * 5
	LOD R12,(R2+212)
	LOD R13,5
	MUL R12,R13

	# var @t12 : int

	# @t12 = @t11 + k
	STO (R2+268),R12
	LOD R14,(R2+216)
	ADD R12,R14

	# var @t13 : int

	# @t13 = @t12 * 4
	STO (R2+272),R12
	MUL R12,R6

	# var @t14 : int

	# @t14 = @t10 + @t13
	STO (R2+264),R9
	STO (R2+276),R12
	ADD R9,R12

	# p = @t14
	STO (R2+280),R9

	# *p = 'q'
	STO (R2+248),R9
	LOD R15,113
	STC (R9),R15

	# var @t15 : int

	# @t15 = &a1
	LOD R5,R2
	ADD R5,8

	# var @t16 : int

	# @t16 = i * 100
	LOD R6,(R2+208)
	LOD R7,100
	MUL R6,R7

	# var @t17 : int

	# @t17 = @t15 + @t16
	STO (R2+284),R5
	STO (R2+288),R6
	ADD R5,R6

	# var @t18 : int

	# @t18 = @t17 + 4
	STO (R2+292),R5
	LOD R8,4
	ADD R5,R8

	# var @t19 : int

	# @t19 = @t18 + 52
	STO (R2+296),R5
	LOD R9,52
	ADD R5,R9

	# var @t20 : char

	# @t20 = *@t19
	STO (R2+300),R5
	LDC R10,(R5)

	# output @t20
	STO (R2+304),R10
	LOD R15,R10
	OTC

	# var @t21 : char

	# @t21 = *p
	LOD R11,(R2+248)
	LDC R12,(R11)

	# output @t21
	STO (R2+308),R12
	LOD R15,R12
	OTC

	# var @t22 : int

	# @t22 = &a1
	LOD R13,R2
	ADD R13,8

	# var @t23 : int

	# @t23 = i * 100
	LOD R14,(R2+208)
	MUL R14,R7

	# var @t24 : int

	# @t24 = @t22 + @t23
	STO (R2+312),R13
	STO (R2+316),R14
	ADD R13,R14

	# var @t25 : int

	# @t25 = @t24 + 4
	STO (R2+320),R13
	ADD R13,R8

	# var @t26 : int

	# @t26 = j * 5
	LOD R15,(R2+212)
	LOD R5,5
	MUL R15,R5

	# var @t27 : int

	# @t27 = @t26 + k
	STO (R2+328),R15
	LOD R5,(R2+216)
	ADD R15,R5

	# var @t28 : int

	# @t28 = @t27 * 4
	STO (R2+332),R15
	MUL R15,R8

	# var @t29 : int

	# @t29 = @t25 + @t28
	STO (R2+324),R13
	STO (R2+336),R15
	ADD R13,R15

	# var @t30 : char

	# @t30 = *@t29
	STO (R2+340),R13
	LDC R5,(R13)

	# output @t30
	STO (R2+344),R5
	LOD R15,R5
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
	DBN 0,0
STACK:
