// Size queries: bit width, unpacked array length and range extent of
// declarations of every kind of data type (IEEE 1800-2023 Sec 6.11, 7.2,
// 7.3, 7.4, 6.19), with negative, mixed-sign and signed-literal bounds.
module size_queries(input logic [3:0] in4, output int out32);
  parameter int W = 8;
  parameter logic [11:0] P12 = 12'h0;

  // Nets
  wire        w1;
  wire  [3:0] w4;

  // Packed bit/logic vectors
  logic           l1;
  bit   [3:0]     b4;
  reg   [15:0]    r16;
  logic [7:0]     l8;
  logic [0:7]     l8asc;
  logic [3:0][7:0] l32;
  logic [W-1:0]   lw;
  logic [33'h1_0000_0003:33'h1_0000_0000] lbig;
  logic [-1:-4]   lneg;
  logic [3:-4]    lmix;
  logic [4'sb1111:-2] lsgn;

  // Integer atom and vector types
  byte     by;
  shortint si;
  int      i;
  longint  li;
  integer  ig;
  time     t;

  // Non-integral types
  real      re;
  shortreal sre;
  string    s;
  chandle   ch;
  event     ev;

  // Enumerations
  enum {E_A, E_B, E_C} e_int;
  enum logic [2:0] {E_X, E_Y} e3;
  typedef enum logic [1:0] {E_P, E_Q} e2_t;
  e2_t [2:0] ea;

  // Structures and unions
  typedef struct packed { logic [3:0] a; logic [7:0] b; } ps_t;
  typedef union packed { logic [7:0] a; bit [7:0] b; } pu_t;
  typedef struct { logic [3:0] a; } us_t;
  ps_t       ps;
  pu_t       pu;
  us_t       us;
  ps_t [1:0] psa;
  typedef union tagged packed { void Invalid; int Valid; } vint_t;
  vint_t     vint;

  // Typedef of a vector
  typedef logic [5:0] six_t;
  six_t six;

  // Unpacked arrays
  logic [7:0] mem   [0:3];
  logic [7:0] mem2  [0:3][1:2];
  int         sz    [5];
  int         szw   [W];
  typedef int pair_t [2];
  pair_t      pairs [3];
  int         dyn   [];
  int         q     [$];
  int         bq    [$:7];
  int         aa    [string];
  logic [3:0] dmix  [];

  assign out32 = i;
endmodule
