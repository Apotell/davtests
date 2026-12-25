class c;
  rand bit [3:0] x, y, z;
  constraint c1 { x === 1; }       // 3: error, 4-state operator
  constraint c2 { y !== 0; }       // 4: error, 4-state operator
  constraint c3 { z == 4'bx01x; }  // 5: error, 4-state value
  constraint c4 { x == 2; }        // 6: legal
endclass
