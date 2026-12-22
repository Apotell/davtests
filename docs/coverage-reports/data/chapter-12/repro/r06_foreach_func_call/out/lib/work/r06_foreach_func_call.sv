module top;
  typedef int arr_t[4];
  function arr_t f();
    foreach (f[i]) f[i] = i;
  endfunction
  initial begin
    foreach (f()[i]) $display(i);
  end
endmodule
