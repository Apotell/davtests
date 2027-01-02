/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.


/*
:name: dpi_declarations_legal
:description: legal DPI import and export declarations
:tags: 35.4 35.5.2 35.5.3 35.5.4 35.5.5 35.5.6 35.5.6.1 35.7 35.8
*/

typedef struct packed { bit [3:0] a; logic b; } pk_t;
typedef enum bit [1:0] { E0, E1 } en_t;
typedef struct { int i; real r; } us_t;

import "DPI-C" function int unit_f();

module top;
  import "DPI-C" function void myInit();
  import "DPI-C" pure function real sin(real x);
  import "DPI-C" context function int ctx_f(input int a);
  import "DPI-C" function chandle newQueue(input string name_of_queue);
  import "DPI-C" newQueue = function chandle newAnonQueue(input string s = "");
  import "DPI-C" init_1 = function void \init[1] ();
  import "DPI-C" function int \begin ();
  import "DPI-C" task checkResults(input string s, bit [511:0] packet);
  import "DPI-C" context task ctx_t(output int o);
  import "DPI-C" function byte r_byte();
  import "DPI-C" function shortint r_shortint();
  import "DPI-C" function longint r_longint();
  import "DPI-C" function shortreal r_shortreal();
  import "DPI-C" function string r_string();
  import "DPI-C" function bit r_bit();
  import "DPI-C" function logic r_logic();
  import "DPI-C" function void args(input time t, integer i, inout pk_t p, output en_t e,
                                    input us_t u, input int ua [3:0]);
  import "DPI-C" function void open_args(input bit [] a, logic [31:0] b [], logic [] c [3:1],
                                         bit [] d [], input us_t m [][]);
  export "DPI-C" function ef;
  export "DPI-C" ef2_c = function ef2;
  export "DPI-C" f_plus = function \f+ ;
  export "DPI-C" task et;
  function int ef(input int x); return x; endfunction
  function void ef2(); endfunction
  function void \f+ (); endfunction
  task et(input int x); endtask
endmodule

package p;
  import "DPI-C" function int pf(int a);
  export "DPI-C" function pe;
  function int pe(); return 0; endfunction
endpackage

interface ifc;
  import "DPI-C" function int if_f();
  export "DPI-C" function ie;
  function void ie(); endfunction
endinterface

program prg;
  import "DPI-C" function int pg_f();
endprogram
