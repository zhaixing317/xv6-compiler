	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var arr : array of int

	# var i : int

	# var j : int

	# i = 0
	LOD R5,0

	# label L1
	STO (R2+108),R5
L1:

	# var @t0 : int

	# @t0 = (i < 5)
	LOD R5,(R2+108)
	LOD R6,5
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t0 goto L3
	STO (R2+116),R5
	TST R5
	JEZ L3

	# j = 0
	LOD R7,0

	# label L4
	STO (R2+112),R7
L4:

	# var @t2 : int

	# @t2 = (j < 5)
	LOD R5,(R2+112)
	LOD R6,5
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t2 goto L6
	STO (R2+120),R5
	TST R5
	JEZ L6

	# var @t6 : int

	# @t6 = &arr
	LOD R7,R2
	ADD R7,8

	# var @t7 : int

	# @t7 = i * 5
	LOD R8,(R2+108)
	MUL R8,R6

	# var @t8 : int

	# @t8 = @t7 + j
	STO (R2+128),R8
	LOD R9,(R2+112)
	ADD R8,R9

	# var @t9 : int

	# @t9 = @t8 * 4
	STO (R2+132),R8
	LOD R10,4
	MUL R8,R10

	# var @t10 : int

	# @t10 = @t6 + @t9
	STO (R2+124),R7
	STO (R2+136),R8
	ADD R7,R8

	# var @t4 : int

	# @t4 = i * 10
	LOD R11,(R2+108)
	LOD R12,10
	MUL R11,R12

	# var @t5 : int

	# @t5 = @t4 + j
	STO (R2+144),R11
	ADD R11,R9

	# *@t10 = @t5
	STO (R2+140),R7
	STO (R2+148),R11
	STO (R7),R11

	# label L5
L5:

	# var @t3 : int

	# @t3 = j + 1
	LOD R5,(R2+112)
	LOD R6,1
	ADD R5,R6

	# j = @t3
	STO (R2+152),R5

	# goto L4
	STO (R2+112),R5
	JMP L4

	# label L6
L6:

	# label L2
L2:

	# var @t1 : int

	# @t1 = i + 1
	LOD R5,(R2+108)
	LOD R6,1
	ADD R5,R6

	# i = @t1
	STO (R2+156),R5

	# goto L1
	STO (R2+108),R5
	JMP L1

	# label L3
L3:

	# var sum : int

	# sum = 0
	LOD R5,0

	# i = 0
	LOD R6,0

	# label L7
	STO (R2+160),R5
	STO (R2+108),R6
L7:

	# var @t11 : int

	# @t11 = (i < 5)
	LOD R5,(R2+108)
	LOD R6,5
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t11 goto L9
	STO (R2+164),R5
	TST R5
	JEZ L9

	# j = 0
	LOD R7,0

	# label L10
	STO (R2+112),R7
L10:

	# var @t13 : int

	# @t13 = (j < 5)
	LOD R5,(R2+112)
	LOD R6,5
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t13 goto L12
	STO (R2+168),R5
	TST R5
	JEZ L12

	# var @t15 : int

	# @t15 = &arr
	LOD R7,R2
	ADD R7,8

	# var @t16 : int

	# @t16 = i * 5
	LOD R8,(R2+108)
	MUL R8,R6

	# var @t17 : int

	# @t17 = @t16 + j
	STO (R2+176),R8
	LOD R9,(R2+112)
	ADD R8,R9

	# var @t18 : int

	# @t18 = @t17 * 4
	STO (R2+180),R8
	LOD R10,4
	MUL R8,R10

	# var @t19 : int

	# @t19 = @t15 + @t18
	STO (R2+172),R7
	STO (R2+184),R8
	ADD R7,R8

	# var @t20 : int

	# @t20 = *@t19
	STO (R2+188),R7
	LOD R11,(R7)

	# var @t21 : int

	# @t21 = sum + @t20
	LOD R12,(R2+160)
	STO (R2+192),R11
	ADD R12,R11

	# sum = @t21
	STO (R2+196),R12

	# label L11
	STO (R2+160),R12
L11:

	# var @t14 : int

	# @t14 = j + 1
	LOD R5,(R2+112)
	LOD R6,1
	ADD R5,R6

	# j = @t14
	STO (R2+200),R5

	# goto L10
	STO (R2+112),R5
	JMP L10

	# label L12
L12:

	# label L8
L8:

	# var @t12 : int

	# @t12 = i + 1
	LOD R5,(R2+108)
	LOD R6,1
	ADD R5,R6

	# i = @t12
	STO (R2+204),R5

	# goto L7
	STO (R2+108),R5
	JMP L7

	# label L9
L9:

	# output sum
	LOD R5,(R2+160)
	LOD R15,R5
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
