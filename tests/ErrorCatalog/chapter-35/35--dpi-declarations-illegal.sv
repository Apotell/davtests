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
:name: dpi_declarations_illegal
:description: DPI import and export declarations the standard forbids
:tags: 35.4 35.5.2 35.5.4 35.5.5 35.5.6 35.5.6.1 35.7
*/

class C;
  int i;
endclass

module m_pure;
  import "DPI-C" pure function void pv(input int a);
  import "DPI-C" pure function int po(output int a);
  import "DPI-C" pure function int pio(inout int a);
endmodule

module m_result;
  import "DPI-C" function integer ri();
endmodule

module m_linkage;
  import "DPI-C" function int \foo.bar ();
  function void \g+ (); endfunction
  export "DPI-C" function \g+ ;
endmodule

module m_sig_a;
  import "DPI-C" function int sg(input int x);
endmodule

module m_sig_b;
  import "DPI-C" function int sg(input real x);
endmodule

module m_formals;
  import "DPI-C" function void rf(ref int a);
  import "DPI-C" function void cf(input C obj);
  import "DPI-C" function void evf(input event e);
  import "DPI-C" function void op(input bit [] [3:0] a);
endmodule

module m_two_imports;
  import "DPI-C" function int ti(input int a);
  import "DPI-C" function int ti(input int a);
endmodule

module m_export_types;
  function void eo(input int a[]); endfunction
  export "DPI-C" function eo;
  function logic [7:0] er(); return 0; endfunction
  export "DPI-C" function er;
  function void ec(input C obj); endfunction
  export "DPI-C" function ec;
endmodule

module m_export_twice;
  function void et2(); endfunction
  export "DPI-C" function et2;
  export "DPI-C" function et2;
endmodule

module m_export_same_c;
  function void ea(); endfunction
  function void eb(); endfunction
  export "DPI-C" same_c = function ea;
  export "DPI-C" same_c = function eb;
endmodule

package p_other;
  function int pf(); return 0; endfunction
endpackage

module m_export_other;
  import p_other::*;
  export "DPI-C" function pf;
endmodule
