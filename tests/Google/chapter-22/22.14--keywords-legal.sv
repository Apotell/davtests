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
:name: keywords_legal
:description: identifiers that are not reserved under the version_specifier in effect
:tags: 22.14 22.14.1 22.14.2 22.14.3 22.14.4 22.14.5 22.14.6 22.14.7 22.14.8
*/

`begin_keywords "1364-2001"
`begin_keywords "1364-1995"
module k1995;
  reg generate;
endmodule
`end_keywords
module k2001;
  reg logic;
  wire uwire;
endmodule
`resetall
module k2001_after_resetall;
  reg logic;
endmodule
`end_keywords

`begin_keywords "1364-2001-noconfig"
module knoconfig;
  reg config, library, design, cell;
endmodule
`end_keywords

`begin_keywords "1364-2005"
module k2005;
  reg logic;
endmodule
`end_keywords

`begin_keywords "1800-2005"
module k1800_2005;
  logic checker;
endmodule
`end_keywords

`begin_keywords "1800-2009"
module k1800_2009;
  logic soft, nettype, implements, interconnect;
endmodule
`end_keywords

`begin_keywords "1800-2012"
module k1800_2012;
  logic x;
endmodule
`end_keywords

// The pair is completed in 22.14--keywords-legal-next.sv, compiled after this file.
`begin_keywords "1364-2001"
