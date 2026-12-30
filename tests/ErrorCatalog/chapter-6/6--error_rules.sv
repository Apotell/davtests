/*
:name: chapter6_error_rules
:description: IEEE 1800-2023 Clause 6 error scenarios that parse cleanly
:tags: 6.5 6.6.7 6.6.8 6.7 6.7.1 6.12 6.14 6.18 6.19 6.20.5 6.20.6 6.20.7 6.21 6.24.1 6.24.3
*/

// Every scenario below is derived from one row of the SV error catalog
// (filtered set). The "catalog row N" comment is the link back to that row;
// the matching gtest is named RowN_...
//
// This file holds only the scenarios that parse without a syntax error, so a
// single compilation observes all of them at once. Rows 13, 18 and 25 raise
// syntax errors and live in the sibling _inv*.sv fixtures instead -- see
// those files for why each is kept separate.

// catalog row 8 | 6.5 | COMP
// A continuous assignment is implied when a variable is connected to an
// input port declaration; this makes any assignment to a variable declared
// as an input port illegal.
module r8_m(input var logic r8_d);
  initial r8_d = 1'b1; // illegal - assignment to input port variable
endmodule

// catalog row 9 | 6.6.7 | COMP
// The data type of a user-defined nettype is restricted to a 4-state
// integral type, a 2-state integral type with 2-state members, a
// real/shortreal type, or a fixed-size unpacked array/struct/union
// recursively composed of these; any other data type (e.g. a string, class,
// dynamic array, or queue) is illegal.
nettype string r9_badnet; // illegal - string is not a valid nettype data type

// catalog row 10 | 6.6.7 | COMP
// A user-defined resolution function for a nettype with data type T shall be
// a function whose return type is T and whose single input argument is a
// dynamic array of elements of type T.
typedef struct { real f; } r10_t;
function automatic int r10_bad (input r10_t d[]); return 0; endfunction
nettype r10_t r10_wt with r10_bad; // illegal - return type is not T

// catalog row 11 | 6.6.8 | COMP
// An interconnect net or port shall not be used in any procedural context,
// nor in any continuous or procedural continuous assignment.
module r11_m;
  interconnect r11_w1;
  assign r11_w1 = 1;            // illegal - continuous assignment
  initial $display(r11_w1);     // illegal - procedural context
endmodule

// catalog row 12 | 6.7.1 | COMP
// A valid data type for a net with a built-in net type shall be a 4-state
// integral type or a fixed-size unpacked array/structure/union recursively
// composed of valid net data types; 2-state and real data types are not
// valid net data types.
module r12_m;
  wire bit r12_b;   // illegal - 2-state data type for a net
  wire real r12_r;  // illegal - real data type for a built-in net type
endmodule

// catalog row 13 | 6.9.2 | COMP
// If a net is declared with the vectored keyword, an implementation may
// (optionally) disallow bit-selects, part-selects, and strength
// specifications on that net.
//
// COMP_ILLEGAL_VECTORED_SELECT (WARNING, not ERROR): 6.9.2 says an
// implementation MAY disallow the select, not that it shall -- this is an
// optional restriction, not a violation, so a tool that permits it (as HLC
// currently does) is equally standard-conformant. The code exists only so
// the option has somewhere to report through if HLC ever chooses to enforce
// it; its %s names the select expression plus its enclosing design element.
//
// Kept in its own fixture: the catalog's own source used "logic vectored
// [15:0] a" (a variable, not a net), which HLC's grammar rejects outright --
// 'vectored' is a net_declaration-only keyword (IEEE 1800-2023 Annex A.2.1.3,
// net_declaration ::= ... [ vectored | scalared ] ...; it does not appear in
// the data_declaration production a 'logic' variable uses), so that spelling
// never reaches this row's rule at all. Rewritten below as a proper net
// declaration ("wire vectored") so the bit-select is the only thing under
// test.
module r13_m;
  wire vectored [15:0] r13_a;
  assign r13_a[1] = 1; // optional - an implementation MAY disallow this bit-select of a vectored net (6.9.2)
endmodule

// catalog row 14 | 6.12 | COMP
// Edge event controls (posedge, negedge, edge) shall not be applied to real
// variables.
// Reference of existing case is already in
// tests/Google/chapter-6/6.12--real_edge.sv.
module r14_m;
  real r14_r;
  always @(posedge r14_r) ; // illegal - edge event control on a real variable
endmodule

// catalog row 15 | 6.12 | COMP
// Real index expressions of bit-selects or part-selects of vectors are
// prohibited.
// Reference of existing case is already in
// tests/Google/chapter-6/6.12--real_bit_select_idx.sv.
module r15_m;
  logic [7:0] r15_v;
  real r15_idx = 1.0;
  logic r15_b;
  initial r15_b = r15_v[r15_idx]; // illegal - real index expression in a bit-select
endmodule

// catalog row 16 | 6.14 | COMP
// Ports shall not have the chandle data type.
module r16_m(input chandle r16_h); // illegal - chandle used as a port type
endmodule

// catalog row 17 | 6.14 | COMP
// Only equality/inequality and case equality/inequality against another
// chandle or null are valid operators on chandle variables; any other
// operator or expression use is illegal.
module r17_m;
  chandle r17_h1, r17_h2;
  int r17_i;
  initial r17_i = (r17_h1 < r17_h2); // illegal - relational operator on chandles
endmodule

// catalog row 18 | 6.18 | COMP
// Hierarchical references to type identifiers shall not be allowed
// (interface-port-based typedefs are not hierarchical references and are
// permitted).
//
// Kept in its own fixture: HLC's grammar does not accept an instance-prefixed
// name ("u.data_t") in a data_type position at all -- the IEEE 1800-2023
// Annex A.2.2.1 data_type grammar only allows a ps_type_identifier
// ([package_scope] type_identifier), not an arbitrary hierarchical prefix, so
// this is a PARSE-level rejection rather than a semantic one. See Row18.
module r18_sub; typedef int r18_data_t; endmodule
module r18_top;
  r18_sub u();
  u.r18_data_t v; // illegal - hierarchical reference to a type identifier
endmodule

// catalog row 19 | 6.18 | COMP
// It shall be an error if a basic data type was specified by a forward type
// declaration and the actual type definition does not conform to the
// specified basic data type.
module r19_m;
  typedef enum r19_e_t;
  typedef struct { int a; } r19_e_t; // illegal - actual type is not an enum
endmodule

// catalog row 20 | 6.18 | COMP
// Use of the class scope resolution operator on a prefix that is an
// incomplete forward type or an interface-based typedef shall be restricted
// to typedef declarations, the type operator, and type parameter
// assignments; it shall be an error if the prefix does not resolve to a
// class.
//
// NOTE: HLC currently reports COMP_MULTIPLY_DEFINED_TYPEDEF at the "class
// r20_c" declaration below, treating the later full class definition as
// redeclaring the earlier forward "typedef r20_c;" -- a separate, unrelated
// defect from the rule this row tests (forward class typedefs are meant to
// be completed this way, not rejected). See Row20's skip message.
typedef r20_c;
module r20_m;
  r20_c::T x;             // illegal - C is an incomplete forward type used outside a typedef
  typedef r20_c::T r20_ct;   // legal
endmodule
class r20_c; typedef int T; endclass

// catalog row 21 | 6.19 | COMP
// The optional value of an enum named constant is an elaboration-time
// constant expression; hierarchical names and const variables are not
// allowed in it.
module r21_sub; parameter P = 1; endmodule
module r21_m;
  r21_sub u();
  const int r21_cv = 2;
  enum {r21_a = u.P, r21_b = r21_cv} r21_e; // illegal - hierarchical name and const variable
endmodule

// catalog row 22 | 6.20.5 | COMP
// parameter and localparam shall not be assigned a constant expression that
// includes any specify parameters.
module r22_m;
  specparam r22_dhold = 1.0;
  parameter r22_regsize = r22_dhold + 1.0; // illegal - specparam assigned to a parameter
endmodule

// catalog row 23 | 6.20.6 | COMP
// A constant declared with the const keyword acts like a variable that
// cannot be written; assigning to it (or to a const member of a const
// object) after its initialization is illegal.
module r23_m;
  const int r23_c = 5;
  initial r23_c = 6; // illegal - write to a const constant
endmodule

// catalog row 24 | 6.20.7 | COMP
// $ may be assigned only to a value parameter of a simple bit vector type,
// and a parameter to which $ is assigned may be used only where $ may be
// specified as a literal constant; $ parameters are not permitted in queue
// contexts.
module r24_m;
  parameter r24_r2 = $;
  int r24_q[$:r24_r2];    // illegal - $ parameter used in a queue context
  parameter real r24_rp = $; // illegal - $ assigned to a non-simple-bit-vector parameter
endmodule

// catalog row 25 | 6.21 | COMP
// A variable declaration shall precede any simple (non-hierarchical)
// reference to that variable, and variable declarations shall precede any
// statements within a procedural block.
//
// Kept in its own fixture: HLC's grammar itself cannot parse a plain
// statement followed by a variable declaration inside the same procedural
// block ("no viable alternative at input 'int x'") -- once it has committed
// to the statement production it can no longer back into a declaration, so
// this is a PARSE-level rejection rather than a semantic one. See Row25.
module r25_m;
  initial begin
    r25_x = 1;   // illegal - statement precedes the declaration below
    int r25_x;
  end
endmodule

// catalog row 26 | 6.21 | COMP
// Hierarchical references shall not be used to access variables declared in
// unnamed blocks by name.
module r26_sub;
  initial begin
    int r26_v;
  end
endmodule
module r26_top;
  r26_sub u();
  initial u.r26_v = 1; // illegal - hierarchical reference into an unnamed block
endmodule

// catalog row 27 | 6.21 | COMP
// An explicit static or automatic keyword shall be required when an
// initialization value is specified as part of the declaration of a
// variable in a context where the variable could legally be declared
// automatic.
module r27_m;
  initial begin
    int r27_svar2 = 2; // illegal - static/automatic needed to show intent
  end
endmodule

// catalog row 28 | 6.21 | COMP
// Automatic variables and elements of dynamically sized array variables
// shall not be written with nonblocking, continuous, or procedural
// continuous assignments.
module r28_m;
  int r28_dyn[];
  assign r28_dyn[0] = 1; // illegal - continuous assignment to a dynamic array element
  task automatic r28_t(); int r28_a; r28_a <= 1; endtask // illegal - nonblocking write to automatic
endmodule

// catalog row 29 | 6.21 | COMP
// References to automatic variables and to elements or members of dynamic
// variables shall be limited to procedural blocks.
module r29_m;
  int r29_dyn[];
  wire r29_w = r29_dyn[0]; // illegal - dynamic variable element referenced outside a procedural block
endmodule

// catalog row 30 | 6.24.1 | COMP
// The expression inside a cast shall be an integral value when the cast
// changes the size or the signing.
module r30_m;
  real r30_r;
  logic [7:0] r30_v;
  initial r30_v = 8'(r30_r); // illegal - non-integral expression in a size cast
endmodule

// catalog row 31 | 6.24.3 | COMP
// An associative array type or a class shall be illegal as the destination
// type of a bit-stream cast.
module r31_m;
  typedef int r31_aa_t[string];
  int r31_src;
  initial begin
    r31_aa_t r31_d = r31_aa_t'(r31_src); // illegal - associative array as bit-stream cast destination
  end
endmodule

// catalog row 32 | 6.24.3 | COMP
// If the source and destination of a bit-stream cast are both fixed-size
// types of different sizes and either type is unpacked, the cast shall
// generate a compile-time error; if either contains dynamically sized
// types, a size mismatch shall be an error as soon as it can be determined
// (compile time or run time).
module r32_m;
  struct {bit [7:0] a; shortint b;} r32_s;
  int r32_b = int'(r32_s);                     // illegal - 24-bit unpacked source to 32-bit int
endmodule

// 6.6.7, Annex A.2.1.3/A.2.2.1 | COMP (not a catalog row)
// A nettype name declares a net (a net declaration or a port); it is not a
// data type, so a variable, a struct member, a typedef or a subroutine
// argument shall not be declared with it.
nettype real ntdt_net;
module ntdt_m;
  ntdt_net ntdt_ok;                                                  // legal - a net of the nettype
  var ntdt_net ntdt_v;                                               // illegal - var makes it a variable
  typedef ntdt_net ntdt_t;                                           // illegal - typedef of a nettype
  typedef struct { ntdt_net ntdt_m; } ntdt_s;                        // illegal - struct member
  function automatic void ntdt_f(input ntdt_net ntdt_a); endfunction // illegal - subroutine argument
endmodule

// 6.7, Annex A.2.1.3/A.2.2.1 | COMP (not a catalog row)
// A net type keyword is followed by a data type; a net of a user-defined
// nettype is declared with the nettype name alone.
module ntkw_m(input wire ntdt_net ntkw_p); // illegal - net type keyword before a nettype
  wire ntdt_net ntkw_w;                     // illegal - net type keyword before a nettype
endmodule

// catalog row 20 (continued) | 6.18, 8.23 | COMP
// The same rule for the class forms of a forward typedef: until the class is
// defined, C::T selects a type only in a typedef, a type operator or a type
// parameter assignment.
module r20b_m;
  typedef class r20b_c;
  typedef interface class r20b_i;
  typedef r20b_i::T r20b_it;                             // legal - a typedef
  class r20b_d;
    r20b_c::T r20b_x;                                    // illegal - a class property
    function void r20b_f(r20b_i::T r20b_a); endfunction  // illegal - an argument type
    function void r20b_g(r20b_it r20b_b); endfunction    // legal - the typedef above
  endclass
  class r20b_c; typedef int T; endclass
  interface class r20b_i; typedef logic [3:0] T; endclass
  r20b_c::T r20b_y;                                      // legal - r20b_c is defined above
endmodule

// catalog row 12 (continued) | 6.7.1, 6.11.2, 6.19, 7.2.1, 7.3.1 | COMP
// A valid net data type is 4-state integral, or a fixed-size unpacked array,
// struct or union whose every element is valid. The rule follows typedefs,
// enum base types and aggregate members.
module r12b_m;
  typedef struct packed { bit a; bit [2:0] b; } r12b_p2_t;
  typedef struct packed { bit a; logic [2:0] b; } r12b_p4_t;
  typedef union packed { bit [3:0] a; logic [3:0] b; } r12b_u4_t;
  typedef struct { logic a; int b; } r12b_ubad_t;
  typedef struct { logic a; logic [3:0] b; } r12b_uok_t;
  typedef enum {R12B_A, R12B_B} r12b_eint_t;
  typedef enum logic [1:0] {R12B_C, R12B_D} r12b_elog_t;
  typedef int r12b_int_t;
  typedef logic [3:0] r12b_nib_t;
  nettype real r12b_rnet;
  wire byte r12b_byte;              // illegal - 2-state
  wire shortint r12b_shortint;      // illegal - 2-state
  wire int r12b_int;                // illegal - 2-state
  wire longint r12b_longint;        // illegal - 2-state
  wire realtime r12b_realtime;      // illegal - not integral
  wire string r12b_string;          // illegal - not integral
  wire r12b_p2_t r12b_p2;           // illegal - packed struct of 2-state members only
  wire r12b_ubad_t r12b_ubad;       // illegal - unpacked struct with an int member
  wire r12b_eint_t r12b_eint;       // illegal - enum with the default int base type
  wire r12b_int_t r12b_tint;        // illegal - typedef of int
  wire int r12b_aint [4];           // illegal - array of int
  wire integer r12b_integer;        // legal - 4-state
  wire time r12b_time;              // legal - 4-state
  wire r12b_p4_t r12b_p4;           // legal - packed struct with a logic member
  wire r12b_u4_t r12b_u4;           // legal - packed union with a logic member
  wire r12b_uok_t r12b_uok;         // legal - unpacked struct of logic members
  wire r12b_elog_t r12b_elog;       // legal - enum with a logic base type
  wire r12b_nib_t r12b_tnib;        // legal - typedef of logic [3:0]
  wire logic [3:0] r12b_alog [2];   // legal - fixed-size array of logic [3:0]
  r12b_rnet r12b_rn;                // legal - user-defined nettype, rules of 6.6.7
  wire logic r12b_clog [$clog2(8)]; // legal - fixed-size array, the size is a constant function call
endmodule

// An input port declared with only a data type is a net (23.2.2.3).
module r12b_port_m(input bit r12b_in, input logic r12b_in_ok);
endmodule

// 6.20.2, 11.2.1 | COMP (not a catalog row)
// A value parameter's default is a constant expression: it can name a parameter, an enumerated name, a genvar,
// a package item or a constant function, but not a net or a variable.
package pdef_pkg;
  localparam int PDEF_C = 2;
endpackage
class pdef_k;
  static int pdef_sv = 3;
endclass
module pdef_m;
  logic pdef_v;
  wire pdef_w;
  localparam int PDEF_Q = 3;
  typedef enum {PDEF_A, PDEF_B} pdef_e;
  function automatic int pdef_f(int pdef_x); return pdef_x; endfunction
  parameter int pdef_p1 = pdef_v;                      // illegal - a variable
  localparam int pdef_p2 = pdef_w;                     // illegal - a net
  parameter int pdef_p3 = pdef_k::pdef_sv;             // illegal - a static class variable
  parameter int pdef_ok1 = PDEF_Q;                     // legal - a localparam
  parameter int pdef_ok2 = PDEF_Q + 1;                 // legal - an expression of parameters
  parameter int pdef_ok3 = pdef_pkg::PDEF_C;           // legal - a package constant
  parameter pdef_e pdef_ok4 = PDEF_B;                  // legal - an enumerated name
  parameter int pdef_ok5 = pdef_f(2);                  // legal - a constant function
  parameter int pdef_ok6 = $clog2(PDEF_Q);             // legal - a constant system function
  parameter int pdef_ok7 = $bits(pdef_v);              // legal - $bits of a fixed-size type
  parameter int pdef_p4 = pdef_v + 1;                  // illegal - a variable in an operation
  localparam int pdef_p5 = pdef_f(pdef_w);             // illegal - a net as a function argument
  parameter type pdef_t1 = pdef_v;                     // illegal - a variable, not a type
  parameter type pdef_t2 = pdef_w;                     // illegal - a net, not a type
  parameter type pdef_t3 = PDEF_Q;                     // illegal - a value parameter, not a type
  parameter type pdef_t4 = pdef_e;                     // legal - a typedef
  for (genvar pdef_g = 0; pdef_g < 2; pdef_g++) begin : pdef_b
    localparam int PDEF_G = pdef_g;                    // legal - a genvar
  end
endmodule

// catalog row 28 | 6.21, 12.7.1 | COMP (a for loop variable)
// A variable declared in a for loop header is automatic, so it shall not be
// written with a nonblocking assignment.
module r28b_m;
  logic r28b_clk;
  always @(posedge r28b_clk)
    for (int r28b_i = 0; r28b_i < 2; r28b_i++) r28b_i <= 1; // illegal - nonblocking write to a loop variable
endmodule

// catalog row 30 | 6.24.1 | COMP (the size of a size cast)
// It shall be an error if the size specified in a size cast is zero or
// negative.
module r30b_m;
  logic [7:0] r30b_x;
  logic [7:0] r30b_y;
  assign r30b_y = 0'(r30b_x); // illegal - a cast size of zero
endmodule

// catalog row 32 | 6.24.3 | COMP (a cast in an assignment)
// The size rule of row 32 holds wherever the cast is written, not only in a
// declaration's initializer.
module r32b_m;
  typedef struct {logic [7:0] a; logic [7:0] b;} r32b_s_t;
  typedef logic [7:0] r32b_u_t [3];
  r32b_s_t r32b_s;
  r32b_u_t r32b_u;
  initial r32b_u = r32b_u_t'(r32b_s); // illegal - 16-bit unpacked struct to 24-bit unpacked array
endmodule

// 6.20.2 | COMP (not a catalog row)
// Hierarchical names are not allowed in a parameter's value.
module phier_sub;
  logic phier_v;
endmodule
module phier_m;
  phier_sub phier_u();
  parameter int phier_p1 = phier_u.phier_v;     // illegal - a hierarchical name
  parameter int phier_p2 = phier_u.phier_v + 1; // illegal - a hierarchical name in an operation
endmodule

// 6.9.1: the bounds of a vector shall not contain x or z bits
module xzb_m;
  logic [1'bx:0] xzb_a;  // illegal
  logic [3:1'bz] xzb_b;  // illegal
endmodule
