package p;
  wire v;                // 2 legal: a net without an assignment
  wire w = 1'b1;         // 3 illegal: net declaration assignment
  wire [3:0] u = 4'hf;   // 4 illegal: net declaration assignment
endpackage
