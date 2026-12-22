module top;
  int a1[3];
  int a2[3];
  byte a3[3];
  int a4[4];
  logic b;
  initial begin
    b = (a1 == a3);
    b = (a1 == a4);
    b = (a1 == a2);
  end
endmodule
// line 8: illegal, element types int and byte are not equivalent (11.2.2)
// line 9: illegal, 3 and 4 elements are not equivalent (11.2.2)
// line 10: control, legal
