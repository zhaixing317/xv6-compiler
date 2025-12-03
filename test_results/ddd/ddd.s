	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a : array of struct Row

	# var p : int

	# var @t0 : int

	# @t0 = &a
	LOD R5,R2
	ADD R5,8

	# var @t1 : int

	# @t1 = @t0 + 80
	STO (R2+212),R5
	LOD R6,80
	ADD R5,R6

	# var @t2 : int

	# @t2 = @t1 + 12
	STO (R2+216),R5
	LOD R7,12
	ADD R5,R7

	# p = @t2
	STO (R2+220),R5

	# var @t3 : int

	# @t3 = 0 * 4
	LOD R8,0
	LOD R9,4
	MUL R8,R9

	# var @t4 : int

	# @t4 = p + @t3
	STO (R2+208),R5
	STO (R2+224),R8
	ADD R5,R8

	# *@t4 = 'n'
	STO (R2+228),R5
	LOD R10,110
	STC (R5),R10

	# var @t5 : int

	# @t5 = 1 * 4
	LOD R5,1
	LOD R6,4
	MUL R5,R6

	# var @t6 : int

	# @t6 = p + @t5
	LOD R7,(R2+208)
	STO (R2+232),R5
	ADD R7,R5

	# *@t6 = 'h'
	STO (R2+236),R7
	LOD R8,104
	STC (R7),R8

	# var @t7 : int

	# @t7 = &a
	LOD R5,R2
	ADD R5,8

	# var @t8 : int

	# @t8 = @t7 + 80
	STO (R2+240),R5
	LOD R6,80
	ADD R5,R6

	# var @t9 : int

	# @t9 = @t8 + 12
	STO (R2+244),R5
	LOD R7,12
	ADD R5,R7

	# var @t10 : char

	# @t10 = *@t9
	STO (R2+248),R5
	LDC R8,(R5)

	# output @t10
	STO (R2+252),R8
	LOD R15,R8
	OTC

	# var @t11 : int

	# @t11 = &a
	LOD R9,R2
	ADD R9,8

	# var @t12 : int

	# @t12 = @t11 + 80
	STO (R2+256),R9
	ADD R9,R6

	# var @t13 : int

	# @t13 = @t12 + 16
	STO (R2+260),R9
	LOD R10,16
	ADD R9,R10

	# var @t14 : char

	# @t14 = *@t13
	STO (R2+264),R9
	LDC R11,(R9)

	# output @t14
	STO (R2+268),R11
	LOD R15,R11
	OTC

	# var pp : int

	# var @t15 : int

	# @t15 = &p
	LOD R12,R2
	ADD R12,208

	# pp = @t15
	STO (R2+276),R12

	# var @t16 : int

	# @t16 = *pp
	STO (R2+272),R12
	LOD R13,(R12)

	# *@t16 = 'q'
	STO (R2+280),R13
	LOD R14,113
	STC (R13),R14

	# var @t17 : int

	# @t17 = &a
	LOD R5,R2
	ADD R5,8

	# var @t18 : int

	# @t18 = @t17 + 80
	STO (R2+284),R5
	LOD R6,80
	ADD R5,R6

	# var @t19 : int

	# @t19 = @t18 + 12
	STO (R2+288),R5
	LOD R7,12
	ADD R5,R7

	# var @t20 : char

	# @t20 = *@t19
	STO (R2+292),R5
	LDC R8,(R5)

	# output @t20
	STO (R2+296),R8
	LOD R15,R8
	OTC

	# var arr : array of int

	# var @t21 : int

	# @t21 = &arr
	LOD R9,R2
	ADD R9,300

	# *@t21 = 10
	STO (R2+320),R9
	LOD R10,10
	STO (R9),R10

	# var @t22 : int

	# @t22 = &arr
	LOD R5,R2
	ADD R5,300

	# var @t23 : int

	# @t23 = *@t22
	STO (R2+324),R5
	LOD R6,(R5)

	# output @t23
	STO (R2+328),R6
	LOD R15,R6
	OTI

	# var @t24 : int

	# @t24 = &arr
	LOD R7,R2
	ADD R7,300

	# var @t25 : int

	# @t25 = 1 * 4
	LOD R8,1
	LOD R9,4
	MUL R8,R9

	# var @t26 : int

	# @t26 = @t24 + @t25
	STO (R2+332),R7
	STO (R2+336),R8
	ADD R7,R8

	# *@t26 = 20
	STO (R2+340),R7
	LOD R10,20
	STO (R7),R10

	# var @t27 : int

	# @t27 = &arr
	LOD R5,R2
	ADD R5,300

	# var @t28 : int

	# @t28 = @t27 + 4
	STO (R2+344),R5
	LOD R6,4
	ADD R5,R6

	# var @t29 : int

	# @t29 = *@t28
	STO (R2+348),R5
	LOD R7,(R5)

	# output @t29
	STO (R2+352),R7
	LOD R15,R7
	OTI

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
STATIC:
	DBN 0,0
STACK:
