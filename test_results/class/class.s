	LOD R2,STACK
	STO (R2),0
	LOD R4,EXIT
	STO (R2+4),R4

	# label main
main:

	# begin

	# var a : char

	# input a
	LOD R5,(R2+8)
	ITC
	LOD R5,R15

	# var p : int

	# var @t0 : int

	# @t0 = &a
	STO (R2+8),R5
	LOD R6,R2
	ADD R6,8

	# p = @t0
	STO (R2+16),R6

	# output p
	STO (R2+12),R6
	LOD R15,R6
	OTI

	# output L1
	LOD R7,L1
	LOD R15,R7
	OTS

	# var @t1 : char

	# @t1 = *p
	LDC R8,(R6)

	# output @t1
	STO (R2+20),R8
	LOD R15,R8
	OTC

	# var force : int

	# var @t2 : char

	# @t2 = *p
	LDC R9,(R6)

	# force = @t2
	STO (R2+28),R9

	# output L1
	LOD R15,R7
	OTS

	# output force
	STO (R2+24),R9
	LOD R15,R9
	OTI

	# end
	LOD R3,(R2+4)
	LOD R2,(R2)
	JMP R3
EXIT:
	END
L1:
	DBS 10,0
STATIC:
	DBN 0,0
STACK:
