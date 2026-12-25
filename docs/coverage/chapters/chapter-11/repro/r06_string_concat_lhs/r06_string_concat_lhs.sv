module top;
  string s1, s2, s;
  initial begin
    {s1, s2} = s;
    s = {s1, s2};
    s = {3{s1}};
  end
endmodule
// line 4: illegal, a string concatenation on the left-hand side of an assignment (11.4.12.2)
// lines 5-6: control, legal string concatenation and replication
