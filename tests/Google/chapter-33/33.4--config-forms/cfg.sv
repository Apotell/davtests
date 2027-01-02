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

// Legal configuration forms (IEEE 1800-2023 Sec 33.4.1 - 33.4.3).

config cfg;
  localparam P = 4;
  design lib1.top;
  default liblist lib1 lib2;
  instance top.u1 liblist lib2 lib1;
  instance top.u2 use bot;
  instance top.u3 use lib2.sub2;
  instance top.u4 use lib1.csub:config;
  cell sub2 liblist;
  cell bot use .W(4), .D();
endconfig : cfg

config csub;
  design top2;
endconfig

config ctwo;
  design lib1.top lib1.top2;
endconfig
