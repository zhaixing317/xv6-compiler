	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# i = 0
	LOD R5,0

	# input j
	LOD R6,(R2+12)
	ITI
	LOD R6,R15

	# label L1
	STO (R2+8),R5
	STO (R2+12),R6
L1:

	# var @t0 : int

	# @t0 = (i < j)
	LOD R5,(R2+8)
	LOD R6,(R2+12)
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t0 goto L2
	STO (R2+16),R5
	TST R5
	JEZ L2

	# output i
	LOD R7,(R2+8)
	LOD R15,R7
	OTI

	# var @t1 : int

	# @t1 = i + 1
	LOD R8,1
	ADD R7,R8

	# i = @t1
	STO (R2+20),R7

	# var @t2 : int

	# @t2 = (i > 10)
	STO (R2+8),R7
	LOD R9,10
	SUB R7,R9
	TST R7
	LOD R3,R1+40
	JGZ R3
	LOD R7,0
	LOD R3,R1+24
	JMP R3
	LOD R7,1

	# ifz @t2 goto L4
	STO (R2+24),R7
	TST R7
	JEZ L4

	# output L3
	LOD R10,L3
	LOD R15,R10
	OTS

	# goto L2
	JMP L2

	# label L4
L4:

	# goto L1
	JMP L1

	# label L2
L2:

	# output L5
	LOD R5,L5
	LOD R15,R5
	OTS

	# label L6
L6:

	# var @t3 : int

	# @t3 = (i < j)
	LOD R5,(R2+8)
	LOD R6,(R2+12)
	SUB R5,R6
	TST R5
	LOD R3,R1+40
	JLZ R3
	LOD R5,0
	LOD R3,R1+24
	JMP R3
	LOD R5,1

	# ifz @t3 goto L7
	STO (R2+28),R5
	TST R5
	JEZ L7

	# output i
	LOD R7,(R2+8)
	LOD R15,R7
	OTI

	# var @t4 : int

	# @t4 = i + 1
	LOD R8,1
	ADD R7,R8

	# i = @t4
	STO (R2+32),R7

	# var @t5 : int

	# @t5 = (i == 10)
	STO (R2+8),R7
	LOD R9,10
	SUB R7,R9
	TST R7
	LOD R3,R1+40
	JEZ R3
	LOD R7,0
	LOD R3,R1+24
	JMP R3
	LOD R7,1

	# ifz @t5 goto L9
	STO (R2+36),R7
	TST R7
	JEZ L9

	# output L8
	LOD R10,L8
	LOD R15,R10
	OTS

	# goto L6
	JMP L6

	# label L9
L9:

	# goto L6
	JMP L6

	# label L7
L7:

	# output L5
	LOD R5,L5
	LOD R15,R5
	OTS

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L8:
	DBS 99,111,110,116,105,110,117,101,0
L5:
	DBS 10,0
L3:
	DBS 98,114,101,97,107,0
STATIC:
	DBN 0,0
STACK:
