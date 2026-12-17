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

// IEEE 1800-2023 Sec 8.9: a static class property is shared by every object of the class; any
// other class property belongs to an object. Sec 6.21: a non-static class property may be written
// with a nonblocking assignment (only continuous and procedural continuous assignments are
// forbidden for it). A static method may create an object with new() (Sec 8.7, 8.10).
module top;
  class Packet;
    static integer fileID = 0;
    integer id;
    rand static int rs;
    static local int sl;
    protected static int ps;
    static event se;
    event e;
    static Packet inst;
    static function Packet get();
      if (inst == null) inst = new();
      return inst;
    endfunction
  endclass

  Packet p;
  logic clk;

  always @(posedge clk) p.id <= 1;
endmodule
