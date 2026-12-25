module m;
endmodule
module top;
  string f = "a.vcd";
  string g = "b.vcd";
  m m1();
  initial begin
    $dumpports(top, f);         // legal (control)
    $dumpports(m1, g);          // legal: a different scope and file (control)
    $dumpports(top, top, f);    // illegal: a scope appears twice in one scope_list
    $dumpports(top, g);         // illegal: top was already given to an earlier call
    $dumpports(m1, f);         // illegal: the file name f was already used
  end
endmodule
