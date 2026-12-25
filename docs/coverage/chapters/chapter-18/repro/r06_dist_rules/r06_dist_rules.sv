class c;
  randc bit [3:0] rc;
  rand bit [3:0] r;
  bit [3:0] nr;
  constraint c1 { rc dist { 0 := 1, [1:15] := 2 }; }   // 5: error, dist on randc
  constraint c2 { nr dist { 0 := 1, 1 := 2 }; }        // 6: error, no rand variable
  constraint c3 { r dist { 0 := 1, default :/ 1 }; }   // 7: legal (control)
endclass
class c2;
  rand bit [3:0] r;
  constraint c4 { r dist { 0 := 1, default := 1 }; }   // 11: error, default with :=
endclass
