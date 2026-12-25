package pkg1;
  class d;
    extern function new();
  endclass
  function d::new();
  endfunction
endpackage
package pkg2;
  program;
    class c;
      extern function new();
    endclass
    function c::new();
    endfunction
  endprogram
endpackage
