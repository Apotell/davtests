class obj; int v; endclass
typedef struct { int a; } us_t;
typedef union { int a; bit [31:0] b; } uu_t;
typedef union tagged packed { bit [7:0] a; bit [7:0] b; } tu_t;
typedef struct packed { rand bit [3:0] a; bit [3:0] b; } bad_ps_t;
typedef union packed { randc bit [7:0] a; bit [7:0] b; } bad_pu_t;
typedef struct packed { bit [3:0] a; bit [3:0] b; } ps_t;
class c;
  randc real r;            // 9: error (control: randc real)
  randc obj h;             // 10: error, object handle randc
  randc us_t s;            // 11: error, unpacked struct randc
  rand uu_t u;             // 12: error, unpacked union rand
  rand tu_t t;             // 13: error, packed tagged union rand
  rand ps_t p;             // 14: legal, packed struct rand
  randc bit [3:0] k;       // 15: legal
  rand obj h2;             // 16: legal, rand object handle
endclass
