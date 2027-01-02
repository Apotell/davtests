/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// Timing check arguments that break a rule the grammar does not express (IEEE 1800-2023): a
// variable as the $width threshold (31.4.4), an edge-control specifier on the $nochange reference
// event (31.4.6) and a net as the notifier (31.6).

// 31.4.4: threshold ::= constant_expression; the "Illegal Calls" list $width ( negedge clr, lim, notif );
module tc31_width_variable_threshold (input clr, output q);
  reg ntfr;
  specify
    $width(negedge clr, 10, ntfr);
  endspecify
endmodule

// 31.4.6: "The reference event can be specified with the posedge or the negedge keyword, but the
// edge-control specifiers (see 31.5) cannot be used."
module tc31_nochange_edge_control (input clk, input d, output q);
  specify
    $nochange(edge [01, 10] clk, d, 0, 0);
  endspecify
endmodule

// 31.6: notifier ::= variable_identifier; "The notifier is a variable".
module tc31_net_notifier (input clk, input d, output q);
  wire ntfr_net;
  specify
    $setup(d, posedge clk, 2, ntfr_net);
  endspecify
endmodule
