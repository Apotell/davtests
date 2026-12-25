package p;
  parameter int PP = $;
endpackage
module top #(parameter int i = $, parameter int j = 5);
  int v;
  localparam bit U1 = $isunbounded(i);    // 6 legal
  localparam bit U2 = $isunbounded(j);    // 7 legal
  localparam bit U3 = $isunbounded(p::PP);// 8 legal: ps_parameter_identifier
  initial begin
    $display($isunbounded(top.i));        // 10 legal: hierarchical_parameter_identifier
    $display($isunbounded(v));            // 11 illegal: v is not a parameter
    $display($isunbounded(3));            // 12 illegal: not a parameter name
  end
endmodule
