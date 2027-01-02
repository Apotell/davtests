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

// Protect pragma directives a compiler accepts (IEEE 1800-2023 Clause 34). The text inside an
// encryption envelope (begin ... end) is cleartext and part of the design.

module top;
`pragma protect data_method="x-caesar", data_keyname="rot13", begin
  wire a;
`pragma protect end
`pragma protect data_method="x-caesar"
`pragma protect data_keyname="rot13"
`pragma protect begin
  wire b;
`pragma protect end
`pragma protect encoding=(enctype="raw", line_length=64, bytes=190)
`pragma protect author="IP author", author_info="v1", comment="not encrypted"
`pragma protect key_keyowner="owner", key_method="rsa", key_keyname="k1"
`pragma protect digest_method="sha1", digest_keyowner="owner", digest_key_method="des-cbc", digest_keyname="d1"
`pragma protect begin
`pragma protect viewport=(object="top.c", access="RW")
  wire c;
`pragma protect end
`pragma protect reset
`pragma reset protect
endmodule
