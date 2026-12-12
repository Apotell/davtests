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

// 23.2.1: the module header carries an optional [lifetime] keyword, which
// sets "the default lifetime (static or automatic) of subroutines defined
// within the module". mh_default has no lifetime keyword; mh_auto has
// "automatic".
module mh_default;
endmodule

module automatic mh_auto;
endmodule

program automatic ph_auto;
endprogram

module mh_top;
  mh_auto u_auto();
  ph_auto u_prog();
endmodule
