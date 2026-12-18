// IEEE 1800-2023 Sec 23.10.2: "Once a parameter is assigned a value, there shall not be another
// assignment to this parameter name." Overriding one parameter twice in the same parameter value
// assignment is in error.

module sub #(parameter int W = 8, parameter type T = int);
endmodule

interface bus_if #(parameter int N = 4);
endinterface

class C #(type T = int, int K = 1);
endclass

module top;
  sub #(.W(1), .W(2)) s1();              // W overridden twice
  sub #(.W(1)) s2();                     // legal
  sub #(.T(byte), .W(3), .T(int)) s3();  // T overridden twice
  sub #(.W(3), .T(byte)) s4();           // legal
  bus_if #(.N(1), .N(2)) b1();           // N overridden twice
  C #(.K(1), .K(2)) c;                   // K overridden twice
  sub #(.W(5)) s5();                     // legal, written before s6
  sub #(.W(5), .W(6)) s6();              // W overridden twice
endmodule
