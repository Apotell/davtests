module mod_m;
  logic [31:0] a, b;
  covergroup cg(int cg_lim);
    coverpoint a;
    coverpoint b;
    aXb : cross a, b {
      function CrossQueueType myFunc1(int f_lim);
        for (int i = 0; i < f_lim; ++i)
          myFunc1.push_back('{i,i});
      endfunction
      bins one = myFunc1(cg_lim);                  // legal
      bins two = '{ '{1,2}, '{3,4} };              // legal
      bins three = myFunc1(cg_lim) matches 2;      // legal
    }
  endgroup
  cg cg_inst = new(3);
  CrossValType cv;                                 // error: type local to the cross
  initial void'(cg_inst.aXb.myFunc1(1));           // error: function local to the cross
endmodule
