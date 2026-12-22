module top;
  int a1[3] = '{1, 2};
  int a2[2][2] = '{1, 2, 3, 4};
  int a3[3] = '{0:1, 1:2};
  int ok1[3] = '{1, 2, 3};
  int ok2[2][2] = '{'{1, 2}, '{3, 4}};
  int ok3[3] = '{0:1, default:0};
  int ok4[3] = '{3{7}};
endmodule
// line 2: illegal, 2 items for 3 elements (10.9.1)
// line 3: illegal, the braces do not match the array dimensions (10.9.1)
// line 4: illegal, element 2 is covered by no rule (10.9.1)
// lines 5-8: control, legal
