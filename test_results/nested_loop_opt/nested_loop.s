	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# var k : int

	# k = 0
	LOD R5,0

	# label L1
	STO (R2+16),R5
L1:

	# var @t0 : int

	# @t0 = (k < 10)
	LOD R5,(R2+16)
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
	STO (R2+20),R5
	TST R5
	JEZ L2

	# i = 0
	LOD R7,0

	# label L3
	STO (R2+8),R7
L3:

	# var @t1 : int

	# @t1 = (i < 10)
	LOD R5,(R2+8)
	LOD R6,10
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t1 goto L4
	STO (R2+24),R5
	TST R5
	JEZ L4

	# var @t2 : int

	# @t2 = 2 * i
	LOD R7,2
	LOD R8,(R2+8)
	MUL R7,R8

	# var @t3 : int

	# @t3 = @t2 + 9
	STO (R2+28),R7
	LOD R9,9
	ADD R7,R9

	# j = @t3
	STO (R2+32),R7

	# output j
	STO (R2+12),R7
	LOD R15,R7
	OTI

	# output L5
	LOD R10,L5
	LOD R15,R10
	OTS

	# var @t4 : int

	# @t4 = i + 1
	LOD R11,1
	ADD R8,R11

	# i = @t4
	STO (R2+36),R8

	# goto L3
	STO (R2+8),R8
	JMP L3

	# label L4
L4:

	# var @t5 : int

	# @t5 = k + 1
	LOD R5,(R2+16)
	LOD R6,1
	ADD R5,R6

	# k = @t5
	STO (R2+40),R5

	# goto L1
	STO (R2+16),R5
	JMP L1

	# label L2
L2:

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L5:
	DBS 10,0
STATIC:
	DBN 0,0
STACK:
