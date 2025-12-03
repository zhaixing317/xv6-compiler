	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var count : int

	# count = 0
	LOD R5,0

	# label L1
	STO (R2+8),R5
L1:

	# var @t0 : int

	# @t0 = (count < 10)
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

	# ifz @t0 goto L2
	STO (R2+12),R5
	TST R5
	JEZ L2

	# var @t1 : int

	# @t1 = count + 1
	LOD R7,(R2+8)
	LOD R8,1
	ADD R7,R8

	# count = @t1
	STO (R2+16),R7

	# goto L1
	STO (R2+8),R7
	JMP L1

	# label L2
L2:

	# output count
	LOD R5,(R2+8)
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
