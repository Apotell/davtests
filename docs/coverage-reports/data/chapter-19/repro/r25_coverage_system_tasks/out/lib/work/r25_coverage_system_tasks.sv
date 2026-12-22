module top;
  real r;
  initial begin
    $set_coverage_db_name("cov.db");   // legal
    $load_coverage_db("cov.db");       // legal
    r = $get_coverage();               // legal
  end
endmodule
