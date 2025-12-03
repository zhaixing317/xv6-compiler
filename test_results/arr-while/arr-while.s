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

	# input i
	LOD R5,(R2+8)
	ITI
	LOD R5,R15

	# j = 0
	LOD R6,0

	# label L1
	STO (R2+8),R5
	STO (R2+12),R6
L1:

	# var @t0 : int

	# @t0 = (j < 10)
	LOD R5,(R2+12)
	LOD R6,10
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t0 goto L2
	STO (R2+56),R5
	TST R5
	JEZ L2

	# var @t1 : int

	# @t1 = &arr1
	LOD R7,R2
	ADD R7,16

	# var @t2 : int

	# @t2 = j * 4
	LOD R8,(R2+12)
	LOD R9,4
	MUL R8,R9

	# var @t3 : int

	# @t3 = @t1 + @t2
	STO (R2+60),R7
	STO (R2+64),R8
	ADD R7,R8

	# *@t3 = i
	STO (R2+68),R7
	LOD R10,(R2+8)
	STO (R7),R10

	# var @t4 : int

	# @t4 = i + 1
	LOD R5,(R2+8)
	LOD R6,1
	ADD R5,R6

	# i = @t4
	STO (R2+72),R5

	# var @t5 : int

	# @t5 = j + 1
	LOD R7,(R2+12)
	ADD R7,R6

	# j = @t5
	STO (R2+76),R7

	# goto L1
	STO (R2+8),R5
	STO (R2+12),R7
	JMP L1

	# label L2
L2:

	# ifz 0 goto L4
	LOD R5,0
	TST R5
	JEZ L4

	# output L3
	LOD R6,L3
	LOD R15,R6
	OTS

	# label L4
L4:

	# label L5
L5:

	# var @t6 : int

	# @t6 = (j > 0)
	LOD R5,(R2+12)
	LOD R6,0
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JGZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t6 goto L6
	STO (R2+80),R5
	TST R5
	JEZ L6

	# var @t7 : int

	# @t7 = j - 1
	LOD R7,(R2+12)
	LOD R8,1
	SUB R7,R8

	# j = @t7
	STO (R2+84),R7

	# var @t8 : int

	# @t8 = &arr1
	LOD R9,R2
	ADD R9,16

	# var @t9 : int

	# @t9 = j * 4
	STO (R2+12),R7
	LOD R10,4
	MUL R7,R10

	# var @t10 : int

	# @t10 = @t8 + @t9
	STO (R2+88),R9
	STO (R2+92),R7
	ADD R9,R7

	# var @t11 : int

	# @t11 = *@t10
	STO (R2+96),R9
	LOD R11,(R9)

	# i = @t11
	STO (R2+100),R11

	# output i
	STO (R2+8),R11
	LOD R15,R11
	OTI

	# goto L5
	JMP L5

	# label L6
L6:

	# output L3
	LOD R5,L3
	LOD R15,R5
	OTS

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L3:
	DBS 10,0
STATIC:
	DBN 0,0
STACK:
