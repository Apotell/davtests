module top;
  int r;
  initial begin : blk
    static int sv = 1;
    r = sv;
    begin : inner
      static int iv = 2;
      r = iv;
      r = sv;
    end
  end
  initial r = blk.sv;
  initial r = top.blk.sv;
  initial r = blk.inner.iv;
endmodule
