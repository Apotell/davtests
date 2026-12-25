class C;
  string m_name;
  extern function int unsigned get_depth();
  virtual function int twice(int x);
    twice = x;
    if (twice != 0) twice = twice * 2;
  endfunction
  function int ok(int x);
    ok = x + 1;
  endfunction
endclass
function int unsigned C::get_depth();
  foreach (m_name[i]) if (m_name[i] == ".") ++get_depth;
endfunction
module top;
  function int depth(string s);
    foreach (s[i]) if (s[i] == ".") ++depth;
  endfunction
endmodule
