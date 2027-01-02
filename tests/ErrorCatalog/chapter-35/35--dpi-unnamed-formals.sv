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


/*
:name: dpi_unnamed_formals
:description: DPI imports whose formal arguments have no names
:tags: 35.5.4
*/

module m_unnamed;
  import "DPI-C" pure function real sin(real);
  import "DPI-C" function chandle newElem(bit [15:0]);
endmodule
