	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a1 : array of struct A

	# var i : int

	# var j : int

	# var k : int

	# i = 0
	LOD R5,0

	# j = 2
	LOD R6,2

	# k = 3
	LOD R7,3

	# var p : int

	# var @t0 : int

	# @t0 = &a1
	LOD R8,R2
	ADD R8,8

	# var @t1 : int

	# @t1 = i * 100
	STO (R2+208),R5
	LOD R9,100
	MUL R5,R9

	# var @t2 : int

	# @t2 = @t0 + @t1
	STO (R2+224),R8
	STO (R2+228),R5
	ADD R8,R5

	# var @t3 : int

	# @t3 = @t2 + 4
	STO (R2+232),R8
	LOD R10,4
	ADD R8,R10

	# var @t4 : int

	# @t4 = j * 5
	STO (R2+212),R6
	LOD R11,5
	MUL R6,R11

	# var @t5 : int

	# @t5 = @t4 + k
	STO (R2+240),R6
	STO (R2+216),R7
	ADD R6,R7

	# var @t6 : int

	# @t6 = @t5 * 4
	STO (R2+244),R6
	MUL R6,R10

	# var @t7 : int

	# @t7 = @t3 + @t6
	STO (R2+236),R8
	STO (R2+248),R6
	ADD R8,R6

	# p = @t7
	STO (R2+252),R8

	# *p = 'q'
	STO (R2+220),R8
	LOD R12,113
	STC (R8),R12

	# var @t8 : int

	# @t8 = &a1
	LOD R5,R2
	ADD R5,8

	# var @t9 : int

	# @t9 = i * 100
	LOD R6,(R2+208)
	LOD R7,100
	MUL R6,R7

	# var @t10 : int

	# @t10 = @t8 + @t9
	STO (R2+256),R5
	STO (R2+260),R6
	ADD R5,R6

	# var @t11 : int

	# @t11 = @t10 + 4
	STO (R2+264),R5
	LOD R8,4
	ADD R5,R8

	# var @t12 : int

	# @t12 = @t11 + 52
	STO (R2+268),R5
	LOD R9,52
	ADD R5,R9

	# var @t13 : char

	# @t13 = *@t12
	STO (R2+272),R5
	LDC R10,(R5)

	# output @t13
	STO (R2+276),R10
	LOD R15,R10
	OTC

	# var @t14 : int

	# @t14 = &a1
	LOD R11,R2
	ADD R11,8

	# var @t15 : int

	# @t15 = @t14 + 4
	STO (R2+280),R11
	ADD R11,R8

	# var @t16 : int

	# @t16 = j * 5
	LOD R12,(R2+212)
	LOD R13,5
	MUL R12,R13

	# var @t17 : int

	# @t17 = @t16 + k
	STO (R2+288),R12
	LOD R14,(R2+216)
	ADD R12,R14

	# var @t18 : int

	# @t18 = @t17 * 4
	STO (R2+292),R12
	MUL R12,R8

	# var @t19 : int

	# @t19 = @t15 + @t18
	STO (R2+284),R11
	STO (R2+296),R12
	ADD R11,R12

	# var @t20 : char

	# @t20 = *@t19
	STO (R2+300),R11
	LDC R15,(R11)

	# output @t20
	STO (R2+304),R15
	LOD R15,R15
	OTC

	# var @t21 : char

	# @t21 = *p
	LOD R5,(R2+220)
	LDC R6,(R5)

	# output @t21
	STO (R2+308),R6
	LOD R15,R6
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
