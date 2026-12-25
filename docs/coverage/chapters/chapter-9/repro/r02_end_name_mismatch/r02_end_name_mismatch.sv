module top;
  initial begin : a
  end : b
  initial fork : f
  join : g
  initial lbl: begin
  end : other
  initial begin : ok
  end : ok
endmodule
// line 3: illegal, end name b differs from block name a (9.3.4)
// line 5: illegal, join name g differs from block name f (9.3.4)
// line 7: illegal, end name other differs from statement label lbl (9.3.4, 9.3.5)
// line 9: control, legal: matching end name
