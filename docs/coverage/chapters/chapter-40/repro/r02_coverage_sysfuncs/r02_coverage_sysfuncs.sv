// 40.3.2: coverage system functions, with the numeric values of the 40.3.1 constants
module m;
  int r;
  initial begin
    r = $clog2(8);                              // control: a known system function
    r = $coverage_control(0, 22, 11, "m");      // SV_COV_START, SV_COV_STATEMENT, SV_COV_HIER
    r = $coverage_get_max(22, 11, "m");
    r = $coverage_get(22, 11, "m");
    r = $coverage_merge(22, "db1");
    r = $coverage_save(22, "db1");
  end
endmodule
