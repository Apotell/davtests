module top;
  class semaphore;
    int k;
    function void put(int n); k = n; endfunction
  endclass
  semaphore s = new;
  initial s.put(1);
endmodule
