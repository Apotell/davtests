module top;
  int i;
  function void g(); break; endfunction
  initial begin
    for (i = 0; i < 4; i++) if (i == 2) break;
    break;
  end
  initial begin
    continue;
  end
endmodule
