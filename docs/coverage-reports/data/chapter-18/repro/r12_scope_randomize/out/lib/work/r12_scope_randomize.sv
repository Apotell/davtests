module top;
  int x, y, ok;
  initial begin
    ok = std::randomize(x) with (x) { x < 10; };   // 4: error, identifier list on a scope randomize
    ok = std::randomize(null);                     // 5: error, null on a scope randomize
    ok = std::randomize(x, y) with { x < y; };     // 6: legal (control)
  end
endmodule
