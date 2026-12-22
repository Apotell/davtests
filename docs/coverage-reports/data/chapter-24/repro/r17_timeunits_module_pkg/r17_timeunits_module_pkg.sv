package pk1;
  timeunit 1ns / 1ps;
  timeunit 1ns / 1ps;
endpackage
package pk2;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endpackage
module m1;
  timeunit 1ns / 1ps;
  timeunit 1ns / 1ps;
endmodule
module m2;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endmodule
interface i1;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endinterface
