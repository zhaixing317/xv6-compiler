	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a1 : struct A

	# var i : int

	# var j : int

	# i = 2
	LOD R5,2

	# j = 3
	LOD R6,3

	# var c : char

	# var @t0 : int

	# @t0 = &a1
	LOD R7,R2
	ADD R7,8

	# var @t1 : int

	# @t1 = @t0 + 4
	STO (R2+224),R7
	LOD R8,4
	ADD R7,R8

	# var @t2 : int

	# @t2 = i * 10
	STO (R2+212),R5
	LOD R9,10
	MUL R5,R9

	# var @t3 : int

	# @t3 = @t2 + j
	STO (R2+232),R5
	STO (R2+216),R6
	ADD R5,R6

	# var @t4 : int

	# @t4 = @t3 * 4
	STO (R2+236),R5
	MUL R5,R8

	# var @t5 : int

	# @t5 = @t1 + @t4
	STO (R2+228),R7
	STO (R2+240),R5
	ADD R7,R5

	# *@t5 = 'x'
	STO (R2+244),R7
	LOD R10,120
	STC (R7),R10

	# c = 'x'
	LOD R5,120

	# var @t6 : int

	# @t6 = &a1
	LOD R6,R2
	ADD R6,8

	# var @t7 : int

	# @t7 = @t6 + 4
	STO (R2+248),R6
	LOD R7,4
	ADD R6,R7

	# var @t8 : int

	# @t8 = i * 10
	LOD R8,(R2+212)
	LOD R9,10
	MUL R8,R9

	# var @t9 : int

	# @t9 = @t8 + j
	STO (R2+256),R8
	LOD R10,(R2+216)
	ADD R8,R10

	# var @t10 : int

	# @t10 = @t9 * 4
	STO (R2+260),R8
	MUL R8,R7

	# var @t11 : int

	# @t11 = @t7 + @t10
	STO (R2+252),R6
	STO (R2+264),R8
	ADD R6,R8

	# var @t12 : char

	# @t12 = *@t11
	STO (R2+268),R6
	LDC R11,(R6)

	# output @t12
	STO (R2+272),R11
	LOD R15,R11
	OTC

	# var @t13 : int

	# @t13 = &a1
	LOD R12,R2
	ADD R12,8

	# var @t14 : int

	# @t14 = @t13 + 4
	STO (R2+276),R12
	ADD R12,R7

	# var @t15 : int

	# @t15 = @t14 + 92
	STO (R2+280),R12
	LOD R13,92
	ADD R12,R13

	# var @t16 : char

	# @t16 = *@t15
	STO (R2+284),R12
	LDC R14,(R12)

	# output @t16
	STO (R2+288),R14
	LOD R15,R14
	OTC

	# output c
	STO (R2+220),R5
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
