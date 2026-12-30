/*
:name: parameter_unbounded
:description: unbounded parameter $ tests
:tags: 6.20.2.1
*/
module top();
	parameter p = $;
	wire clk = 0;
	wire [31:0] a;

	always @(posedge clk) a[0:p] = 23;
endmodule

// $ is legal as a queue bound, in an open range, as a cycle delay bound and as an argument of
// $isunbounded; a $ parameter is not permitted in a queue context (6.20.7).
module unbounded_uses();
	parameter int r2 = $;
	logic clk, b1, b2;
	int x;
	byte q1[$];
	assert property (@(posedge clk) b1 ##[1:$] b2);
	initial begin
		if (x inside {[$:5], [10:$]}) x = q1[$];
		if ($isunbounded(r2)) x = 1;
	end
	int bad_q[$:r2];
endmodule
