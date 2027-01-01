/*
:name: chapter12_error_rules
:description: IEEE 1800-2023 Clause 12 (Procedural programming statements) error scenarios
:tags: 12.4.2 12.5 12.6 12.7.1 12.7.3 12.8
*/

// catalog row 378 | 12.5 | COMP
// The default case_item is optional, but the use of multiple default
// statements in one case statement shall be illegal.
module r378_m;
  logic [1:0] d;
  int r;
  initial
    case (d)
      2'b00: r = 0;
      default: r = 1;
      default: r = 2;
    endcase
endmodule

// catalog row 380 | 12.6 | COMP
// A constant expression used as a leaf pattern shall be of integral type.
typedef union tagged { real R; int I; } r380_u;
module r380_m;
  r380_u u;
  initial
    case (u) matches
      tagged R 1.5 : ;
      default: ;
    endcase
endmodule

// catalog row 384 | 12.7.1 | COMP
// In a for-loop initialization, either all or none of the control variables
// shall be locally declared; mixing a locally declared variable with an
// assignment to a non-local one is illegal.
module r384_m;
  int x;
  initial
    for (x = 0, int y = 0; x < 4; x++) ;
endmodule

// catalog row 385 | 12.7.3 | COMP
// It shall be an error to include a function call as an implicit variable
// declaration in the foreach-loop array identifier.
module r385_m;
  function int get_arr();
  endfunction
  initial
    foreach (get_arr()[i]) ;
endmodule

// catalog row 392 | 12.8 | COMP
// In a function returning a value, the return statement shall have an
// expression of the correct type.
module r392_m;
  function int f();
    return;
  endfunction
endmodule

// 12.4.2: unique, unique0 and priority apply to the entire series of
// conditions; none of them can follow an else.
module qualified_else_m;
  logic [1:0] a;
  int b;
  initial begin
    unique if (a == 0) b = 1;
    else unique if (a == 1) b = 2;
    unique0 if (a == 0) b = 1;
    else unique0 if (a == 1) b = 2;
    priority if (a == 0) b = 1;
    else if (a == 1) b = 2;
    else priority if (a == 2) b = 3;
  end
endmodule

// 12.5: inside follows case only, not casez or casex.
module case_inside_m;
  logic [1:0] a;
  int b;
  initial begin
    casez (a) inside 1: b = 1; endcase
    casex (a) inside 1: b = 1; endcase
  end
endmodule

// 12.6: a pattern has the type of the expression it is matched against, its
// constants are integral, and an identifier appears in it only once.
module pattern_rules_m;
  typedef union tagged {
    struct { bit [3:0] x, y; } a;
    int b;
    void n;
  } u_t;
  u_t t;
  struct { int a; int b; } s;
  struct { real a; int b; } sr;
  int i, w;
  real r;
  initial begin
    case (s) matches '{.v, .v}: w = 1; endcase
    if (s matches '{.v, .v}) w = 1;
    w = s matches '{.v, .v} ? 1 : 0;
    if (i matches tagged b .x) w = 1;
    if (i matches '{.x, .y}) w = 1;
    if (s matches '{.x, .y, .z}) w = 1;
    if (s matches 5) w = 1;
    if (t matches '{.x, .y}) w = 1;
    if (t matches tagged b '{.x, .y}) w = 1;
    if (t matches tagged n 5) w = 1;
    case (i) matches tagged b .x: w = 1; endcase
    if (t matches tagged c .x) w = 1;
    case (t) matches tagged c .x: w = 1; endcase
    if (s matches '{zz: .x}) w = 1;
    if (r matches 1.5) w = 1;
    if (sr matches '{1.5, 2}) w = 1;
    case (r) matches 1.5: w = 1; endcase
  end
endmodule

// 12.6: a pattern can be written in parentheses. This module is legal.
module parenthesized_m;
  typedef union tagged { int b; void n; } u_t;
  u_t t;
  int w;
  initial
    case (t) matches
      (tagged n): w = 1;
      tagged b (.x): w = 2;
    endcase
endmodule
