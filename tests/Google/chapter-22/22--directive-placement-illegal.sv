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
:name: directive_placement_illegal
:description: directives that can only be used outside design elements, used inside a module
:tags: 22.7 22.8 22.9 22.14
:should_fail_because: each directive is written inside a module
*/

module m_ts;
`timescale 1ns/1ps
endmodule

module m_dn;
`default_nettype none
endmodule

module m_ud;
`unconnected_drive pull1
endmodule

module m_bk;
`begin_keywords "1364-2001"
`end_keywords
endmodule
