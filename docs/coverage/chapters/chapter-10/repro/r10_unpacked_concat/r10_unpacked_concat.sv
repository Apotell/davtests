module top;
  int A3[1:3];
  int A9[1:9];
  int aa[int];
  int A2[2] = {1, 2, 3};
  initial begin
    A3 = '{1, 2, 3};
    aa = {1, 2};
    A9 = {9{1}};
    A9 = {A3, {4,5,6,7,8,9}};
    A9 = {A3, '{4,5,6,7,8,9}};
    A9 = '{3{A3}};
    A9 = {A3, 4, 5, A3, 6};
    A9 = '{9{1}};
  end
endmodule
// line 5: illegal, 3 items for a 2-element target (10.10)
// line 8: illegal, an associative array target (10.10)
// line 9: illegal, no replication in an unpacked array concatenation (10.10.1)
// line 10: illegal, {...} is not self-determined here (10.10.1)
// line 11: illegal, '{...} is not self-determined (10.10.1)
// line 12: illegal, A3 is the wrong element type (10.10.1)
// lines 7, 13, 14: control, legal (10.10.1 examples)
