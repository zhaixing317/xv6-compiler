	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a : int

	# var b : int

	# a = 1
	LOD R5,1

	# a = 2
	LOD R6,2

	# a = 10
	LOD R5,10

	# var @t0 : int

	# @t0 = 4 * 5
	LOD R6,4
	LOD R7,5
	MUL R6,R7

	# var @t1 : int

	# @t1 = 3 + @t0
	LOD R8,3
	STO (R2+16),R6
	ADD R8,R6

	# b = @t1
	STO (R2+20),R8

	# a = b
	STO (R2+12),R8

	# var @t2 : int

	# @t2 = a + b
	STO (R2+8),R8
	LOD R5,(R2+12)
	ADD R8,R5

	# var @t3 : int

	# @t3 = (@t2 == 46)
	STO (R2+24),R8
	LOD R9,46
	SUB R8,R9
	TST R8
	LOD R3,R1+40
	JEZ R3
	LOD R8,0
	LOD R3,R1+24
	JMP R3
	LOD R8,1

	# ifz @t3 goto L3
	STO (R2+28),R8
	TST R8
	JEZ L3

	# output L1
	LOD R10,L1
	LOD R15,R10
	OTS

	# goto L4
	JMP L4

	# label L3
L3:

	# output L2
	LOD R5,L2
	LOD R15,R5
	OTS

	# label L4
L4:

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
L2:
	DBS 110,111,0
L1:
	DBS 121,101,115,0
STATIC:
	DBN 0,0
STACK:
