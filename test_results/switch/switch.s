	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var i : int

	# var j : int

	# input i
	LOD R5,(R2+8)
	ITI
	LOD R5,R15

	# var @t3 : int

	# @t3 = i - 3
	STO (R2+8),R5
	LOD R6,3
	SUB R5,R6

	# ifz @t3 goto L5
	STO (R2+16),R5
	TST R5
	JEZ L5

	# var @t4 : int

	# @t4 = i - 2
	LOD R7,(R2+8)
	LOD R8,2
	SUB R7,R8

	# ifz @t4 goto L4
	STO (R2+20),R7
	TST R7
	JEZ L4

	# var @t5 : int

	# @t5 = i - 1
	LOD R9,(R2+8)
	LOD R10,1
	SUB R9,R10

	# ifz @t5 goto L3
	STO (R2+24),R9
	TST R9
	JEZ L3

	# goto L2
	JMP L2

	# label L3
L3:

	# var @t0 : int

	# @t0 = i + 1
	LOD R5,(R2+8)
	LOD R6,1
	ADD R5,R6

	# j = @t0
	STO (R2+28),R5

	# output j
	STO (R2+12),R5
	LOD R15,R5
	OTI

	# goto L1
	JMP L1

	# label L4
L4:

	# var @t1 : int

	# @t1 = i + 2
	LOD R5,(R2+8)
	LOD R6,2
	ADD R5,R6

	# j = @t1
	STO (R2+32),R5

	# output j
	STO (R2+12),R5
	LOD R15,R5
	OTI

	# goto L1
	JMP L1

	# label L5
L5:

	# var @t2 : int

	# @t2 = i + 3
	LOD R5,(R2+8)
	LOD R6,3
	ADD R5,R6

	# j = @t2
	STO (R2+36),R5

	# output j
	STO (R2+12),R5
	LOD R15,R5
	OTI

	# goto L1
	JMP L1

	# label L2
L2:

	# output L6
	LOD R5,L6
	LOD R15,R5
	OTS

	# goto L1
	JMP L1

	# label L1
L1:

	# output L7
	LOD R5,L7
	LOD R15,R5
	OTS

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L7:
	DBS 10,0
L6:
	DBS 110,111,116,32,49,32,50,32,51,0
STATIC:
	DBN 0,0
STACK:
