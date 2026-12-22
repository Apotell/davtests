module top;
  task automatic t;
    int x;
    x <= 1;
  endtask
  int da[];
  int q[$];
  int s;
  int fa[2];
  initial begin
    da[0] <= 1;
    q[0] <= 1;
    s <= 1;
    fa[0] <= 1;
  end
endmodule
// line 4: illegal, a nonblocking assignment to an automatic variable (10.4.2)
// line 11: illegal, to an element of a dynamic array (10.4.2)
// line 12: illegal, to an element of a queue (10.4.2)
// lines 13-14: control, legal: a static variable and an element of a fixed-size array
