module top;
  integer seed;
  int r;
  initial begin
    r = $dist_uniform(seed, 0, 100);  // 5 legal
    r = $dist_exponential(seed, 0);   // 6 illegal (interpretation): mean shall be greater than 0
    r = $dist_poisson(seed, -1);      // 7 illegal (interpretation): mean shall be greater than 0
    r = $dist_chi_square(seed, 0);    // 8 illegal (interpretation): degree_of_freedom > 0
    r = $dist_t(seed, 0);             // 9 illegal (interpretation): degree_of_freedom > 0
    r = $dist_erlang(seed, 0, 10);    // 10 illegal (interpretation): k_stage > 0
    r = $dist_uniform(seed, 0);       // 11 illegal: three arguments
    r = $dist_normal(seed, 0, 1, 2);  // 12 illegal: three arguments
    r = $dist_exponential(5, 10);     // 13 illegal: seed is an inout argument
  end
endmodule
