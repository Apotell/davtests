module top;
  int status, job, inform, value, full;
  initial begin
    $q_initialize(1, 1, 10, status);  // 4 legal
    $q_add(1, 7, 3, status);          // 5 legal
    $q_remove(1, job, inform, status);// 6 legal
    full = $q_full(1, status);        // 7 legal
    $q_exam(1, 2, value, status);     // 8 legal
    $q_initialize(1, 1, 10);          // 9 illegal: four arguments
    $q_exam(1, 2);                    // 10 illegal: four arguments
  end
endmodule
