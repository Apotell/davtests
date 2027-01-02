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

/*
:name: coverage_api
:description: Predefined coverage constants, coverage system functions and FSM pragmas
:tags: 40.3.1 40.3.2 40.4
*/

// 40.3.1: predefined coverage constants, and 40.3.2: the built-in coverage access system
// functions. No macro is defined in this file: the SV_COV_* macros are predefined.

module DUT;
endmodule

module top;
  DUT unit1();
  DUT unit2();

  // 40.3.1 coverage control
  localparam int c_start = `SV_COV_START;
  localparam int c_stop = `SV_COV_STOP;
  localparam int c_reset = `SV_COV_RESET;
  localparam int c_check = `SV_COV_CHECK;
  // 40.3.1 scope definition
  localparam int c_module = `SV_COV_MODULE;
  localparam int c_hier = `SV_COV_HIER;
  // 40.3.1 coverage type identification
  localparam int c_assertion = `SV_COV_ASSERTION;
  localparam int c_fsm_state = `SV_COV_FSM_STATE;
  localparam int c_statement = `SV_COV_STATEMENT;
  localparam int c_toggle = `SV_COV_TOGGLE;
  // 40.3.1 status results
  localparam int c_overflow = `SV_COV_OVERFLOW;
  localparam int c_error = `SV_COV_ERROR;
  localparam int c_nocov = `SV_COV_NOCOV;
  localparam int c_ok = `SV_COV_OK;
  localparam int c_partial = `SV_COV_PARTIAL;

  int status;

  initial begin
    // 40.3.2.1: the four control constants, a definition name (string) and instance names
    status = $coverage_control(`SV_COV_CHECK, `SV_COV_TOGGLE, `SV_COV_HIER, $root.top);
    status = $coverage_control(`SV_COV_RESET, `SV_COV_TOGGLE, `SV_COV_MODULE, "DUT");
    status = $coverage_control(`SV_COV_STOP, `SV_COV_TOGGLE, `SV_COV_HIER, $root.top.unit1);
    status = $coverage_control(`SV_COV_START, `SV_COV_TOGGLE, `SV_COV_HIER, unit2);
    // 40.3.2.2, 40.3.2.3
    status = $coverage_get_max(`SV_COV_STATEMENT, `SV_COV_HIER, "DUT");
    status = $coverage_get(`SV_COV_STATEMENT, `SV_COV_MODULE, unit1);
    // 40.3.2.4, 40.3.2.5
    status = $coverage_save(`SV_COV_FSM_STATE, "run1");
    status = $coverage_merge(`SV_COV_ASSERTION, "run1");
  end
endmodule

// 40.4.8: the FSM of Figure 40-2. The pragmas are comments, so they do not change the declarations.
module m3;
  reg [31:0] cs;
  reg [31:0] /* tool enum MY_FSM */ ns;
  reg [31:0] clk;
  reg [31:0] rst;
  // tool state_vector cs enum MY_FSM
  parameter // tool enum MY_FSM
    p1 = 10,
    p2 = 11,
    p3 = 12;
endmodule
