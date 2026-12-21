module test;

parameter FOO=3;
parameter FOO_REPL={FOO{32'd4}};

parameter DEBUG = FOO_REPL[0+:32];


generate
    genvar i;
    for (i = 0; i < FOO_REPL[0+:32]; i=i+1) begin : genfoo
        $display("test");
    end
endgenerate


endmodule

module items;
  $display("item");
  if (1) $display("bare");
  $finish;
  $info("legal");
  initial $display("procedural");
  generate $display("region"); endgenerate
endmodule

interface items_if;
  $write("interface item");
endinterface

program items_prog;
  $display("program item");
endprogram
