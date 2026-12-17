/*
:name: event_array
:description: Wait on an element of a local and of a package-imported array of events
:tags: 15.5 7.4 26.3
:top_module: m
*/

package p;
  event e[2];
endpackage

module m;
  import p::*;
  event f[2];
  initial @(e[0]);
  initial @(f[1]);
endmodule
