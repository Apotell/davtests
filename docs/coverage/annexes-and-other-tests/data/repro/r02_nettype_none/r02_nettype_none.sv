`default_nettype none
module a (Y, A);
  output Y;
  input A;
  wire w;
  buf b0 (w, A);
  buf b1 (Y, w);
endmodule
module b (output Y, input A);
  buf b1 (Y, A);
endmodule
`default_nettype wire
module c (Y, A);
  output Y;
  input A;
  buf b1 (Y, A);
endmodule
// lines 7 and 10: Y is an output declared without a net type while `default_nettype is none; HLC reports CP3213
// line 16: control, the same after `default_nettype wire: no message
// All 118 Sky130Cell tests with this message are of the first kind
