int g = 5;
package p;
  int ok = 1;
  int x = g;             // 4 illegal: refers to a compilation-unit item
  int y = ok;            // 5 legal: an item of the package
  function int f();
    return g;            // 7 illegal: refers to a compilation-unit item
  endfunction
endpackage
