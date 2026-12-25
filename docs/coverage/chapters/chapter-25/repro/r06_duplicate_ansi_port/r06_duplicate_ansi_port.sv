interface e1_if(input logic a, input logic a);       // 1 illegal: port a defined twice
endinterface
module m1(input logic a, input logic a);             // 3 illegal: the same in a module (control)
endmodule
interface e2_if(input logic b, output logic b);      // 5 illegal: port b defined twice
endinterface
