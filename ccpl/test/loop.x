
# tac list

0x55bff459aeb0	label main
0x55bff459aef0	begin
0x55bff45987d0	var a
0x55bff4598870	var b
0x55bff4598910	var c
0x55bff45989b0	var d
0x55bff4598a50	var e
0x55bff4598af0	var i
0x55bff4598b90	var j
0x55bff4598c30	var k
0x55bff4598c90	input a
0x55bff4598cf0	input b
0x55bff4598d50	input c
0x55bff4598e60	j = 5
0x55bff459aab0	label L4
0x55bff4599000	var t0
0x55bff4599040	t0 = (j > 0)
0x55bff459abf0	ifz t0 goto L5
0x55bff45990a0	output j
0x55bff45991b0	i = 9
0x55bff459a630	label L1
0x55bff45992f0	var t1
0x55bff4599330	t1 = (i > 0)
0x55bff459a770	ifz t1 goto L2
0x55bff4599390	output i
0x55bff4599540	var t2
0x55bff4599580	t2 = b * c
0x55bff4599620	var t3
0x55bff4599660	t3 = a + t2
0x55bff45997a0	var t4
0x55bff45997e0	t4 = a + c
0x55bff45998d0	var t5
0x55bff4599910	t5 = t4 / b
0x55bff45999b0	var t6
0x55bff45999f0	t6 = t3 - t5
0x55bff4599ae0	var t7
0x55bff4599b20	t7 = t6 + 9
0x55bff4599b60	d = t7
0x55bff4599d10	var t8
0x55bff4599d50	t8 = b * c
0x55bff4599df0	var t9
0x55bff4599e30	t9 = a + t8
0x55bff4599f70	var t10
0x55bff4599fb0	t10 = c - a
0x55bff459a0a0	var t11
0x55bff459a0e0	t11 = t10 / b
0x55bff459a180	var t12
0x55bff459a1c0	t12 = t9 - t11
0x55bff459a2b0	var t13
0x55bff459a2f0	t13 = t12 + 9
0x55bff459a330	e = t13
0x55bff459a4f0	var t14
0x55bff459a530	t14 = i - 1
0x55bff459a570	i = t14
0x55bff459a670	goto L1
0x55bff459a730	label L2
0x55bff459a8d0	var t15
0x55bff459a910	t15 = j - 1
0x55bff459a950	j = t15
0x55bff459a9f0	output L3
0x55bff459aaf0	goto L4
0x55bff459abb0	label L5
0x55bff459ac90	output L6
0x55bff459acf0	output d
0x55bff459ad50	output L3
0x55bff459adb0	output e
0x55bff459ae10	output L6
0x55bff459af30	end
