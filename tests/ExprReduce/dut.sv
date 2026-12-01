// A parameter whose value is an addition of two int constants (IEEE 1800-2023 Sec 11.4.3); the test
// reduces it to 5.
module M1;
  parameter param = int'(2) + int'(3);
endmodule
