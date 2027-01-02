/*
:name: chapter13_error_rules
:description: IEEE 1800-2023 Clause 13 (Tasks and functions) error scenarios
:tags: 13.2 13.3 13.3.1 13.3.2 13.4 13.4.1 13.4.2 13.4.3 13.4.4 13.5 13.5.2 13.5.3 13.5.4 13.5.5
*/

// catalog row 402 | 13.4 | COMP
// It shall be illegal to call a function with output, inout or (non-const)
// ref arguments in an event expression, in an expression within a procedural
// continuous assignment, or in an expression that is not within a procedural
// statement.
module r402_m;
  int a, b;
  wire w;
  function int f(output int o);
    o = 1;
    return 2;
  endfunction
  assign w = f(a);
  always @(f(a)) ;
endmodule

// catalog row 404 | 13.4.1 | COMP
// Calling a nonvoid function as if it had no return value shall be legal but
// shall issue a warning; casting the call to void suppresses the warning. The
// void'(f()) call below must stay silent -- it is the negative half of the
// rule and belongs in the same fixture as the positive half.
module r404_m;
  function int f();
    return 1;
  endfunction
  initial begin
    f();
    void'(f());
  end
endmodule

// catalog row 408 | 13.4.3 | COMP
// A constant function shall not have output, inout or ref arguments.
module r408_m;
  function integer cf(input [31:0] v, output [31:0] o);
    o = v;
    cf = v;
  endfunction
  logic [31:0] junk;
  localparam P = cf(8, junk);
endmodule

// catalog row 420 | 13.4.4 | LINT
// Calling a function that schedules an event that cannot become active until
// after the function returns is allowed only when the calling thread was
// created by an initial procedure, an always procedure, or a fork from one of
// those, and in a context where a side effect is allowed; implementations
// shall issue an error at compile time or run time otherwise.
class r420_IntClass; int a; endclass
module r420_m;
  r420_IntClass stack = new();
  function automatic bit watch_for_zero(r420_IntClass p);
    fork forever @p.a; join_none
    return (p.a == 0);
  endfunction
  bit y = watch_for_zero(stack);
endmodule

// catalog row 421 | 13.5 | COMP
// If a subroutine formal argument is declared output or inout, the
// corresponding expression in the call shall be restricted to an expression
// that is valid on the left-hand side of a procedural assignment.
module r421_m;
  task t(output int o);
  endtask
  initial t(1 + 2);
endmodule

// catalog row 432 | 13.5.3 | COMP
// If an unspecified (empty) argument, or an argument omitted via name binding,
// is used for a formal that has no default value, a compiler error shall be
// issued.
module r432_m;
  task read(int j = 0, int k, int data = 1);
  endtask
  initial begin
    read();
    read(1, , 7);
  end
endmodule

// 13.2, 13.4.1: a task or void function returns no value, and a void function
// is not an expression.
module void_rules_m;
  int x;
  function void f1(int a); return a; endfunction
  task t1(); return 1; endtask
  function void f2(); endfunction
  initial begin
    x = f2();
    x = 1 + f2();
    $display("%d", f2());
  end
endmodule

// 13.3.1, 13.4.2: no hierarchical reference into an automatic subroutine.
module automatic_items_m;
  task automatic t(); int a; a = 1; endtask
  function automatic void f(int p); int b; b = p; endfunction
  initial begin
    $display(t.a);
    $display(f.b);
    $display(f.p);
  end
endmodule

// 13.3.2: variables of an automatic task do not appear where they could be
// used after the call.
module automatic_variables_m;
  logic g;
  task automatic t();
    logic a;
    a <= 1;
    assign a = 1;
    assign g = a;
    force g = a;
    g <= @(a) 1;
    $monitor(a);
    $dumpvars(0, a);
  endtask
endmodule

// 13.4: a function does not enable a task.
module function_enables_task_m;
  int i;
  task t(); endtask
  function void f1(); i = 0; t(); endfunction
  function void f2(); begin t(); end endfunction
  function int f3(int a); if (a) t(); return 1; endfunction
endmodule

// 13.4.3: what a constant function cannot contain.
module constant_function_m;
  int v;
  function int reads(int a); return v; endfunction
  function int hierarchical(int a); return constant_function_m.v; endfunction
  function int random(int a); return $random; endfunction
  function int forks(int a); fork v = 1; join_none return 1; endfunction
  function int schedules(int a); v <= 1; return 1; endfunction
  function automatic int by_reference(ref int a); return 1; endfunction
  function int both_ways(inout int a); return 1; endfunction
  localparam P0 = reads(1);
  localparam P1 = hierarchical(1);
  localparam P2 = random(1);
  localparam P3 = forks(1);
  localparam P4 = schedules(1);
  localparam P5 = by_reference(v);
  localparam P6 = both_ways(v);
  if (1) begin : g
    function int generated(int a); return 1; endfunction
    localparam P7 = generated(1);
  end
endmodule

// 13.5, 13.5.5: parentheses that cannot be omitted.
module parentheses_m;
  int x;
  function int f(); return 1; endfunction
  function int d(int a = 1); return 1; endfunction
  initial x = f;
  initial x = d + 1;
  class C;
    function int recursive(int a = 1); void'(recursive); return 0; endfunction
  endclass
endmodule

// 13.5: an output or inout takes what a procedural assignment can write, and a
// call has no more arguments than the subroutine.
module actuals_m;
  wire n;
  localparam P = 1;
  int x;
  task o(output logic a); endtask
  task io(inout logic a); endtask
  function int one(int a); return a; endfunction
  initial begin
    io(1'b1);
    o(n);
    o(P);
    io(n);
    x = one(1, 2);
  end
endmodule

// 13.5.3, 13.5.4: defaults need an ANSI declaration and a name that exists; an
// argument without a default is given.
module default_rules_m;
  int x;
  task t4; input int y = 1; endtask
  task t5(output logic o = nowhere); endtask
  function int g(int a, int b); return a; endfunction
  initial x = g(.a(1));
endmodule

// 13.5.4: positional arguments come before named ones.
module named_first_m;
  int x;
  function int fun(int j = 1, string s = "no"); return j; endfunction
  initial x = fun(.s("yes"), 2);
endmodule

// 13.5.2: ref is not combined with another direction.
module ref_input_m;
  task automatic incr(ref input int a); endtask
endmodule

// 13.5.2: a ref argument is used like an automatic variable, and a ref static
// argument takes only static variables.
module ref_lifetime_m;
  task automatic by_ref(ref int a); a <= 1; endtask
  task automatic by_static_ref(ref static int a); endtask
  task automatic caller(); int local_variable; by_static_ref(local_variable); endtask
endmodule

// 13.3, 13.4: the specifiers of an overridden method. These classes are legal.
class specifiers_base_m;
  virtual function void f(); endfunction
endclass
class specifiers_m extends specifiers_base_m;
  virtual function :extends void f(); endfunction
endclass
