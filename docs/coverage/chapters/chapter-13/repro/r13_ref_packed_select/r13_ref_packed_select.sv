module top;
  logic [7:0] v;
  int arr[4];
  typedef struct { int m; } s_t;
  s_t s;
  task automatic tb(ref logic b); endtask
  task automatic tp(ref logic [3:0] p); endtask
  task automatic ti(ref int i); endtask
  initial begin
    tb(v[1]);
    tp(v[3:0]);
    ti(arr[2]);
    ti(s.m);
  end
endmodule
