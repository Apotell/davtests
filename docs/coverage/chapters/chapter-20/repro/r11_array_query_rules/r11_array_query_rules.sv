module top;
  typedef int dq_t[$];
  typedef logic [16:1] Word;
  Word Ram[0:9];
  int a[3][][5];
  int q[$];
  int n;
  localparam int S1 = $size(Word);        // 8 legal: 16
  localparam int S2 = $size(Ram, 2);      // 9 legal: 16
  localparam int S3 = $left(Ram, 1);      // 10 legal: 0
  localparam int S4 = $size(q);           // 11 illegal: type of q is not fixed-size
  localparam int S5 = $size(Ram, n);      // 12 illegal: dimension is not a constant expression
  initial begin
    n = $size(dq_t);                      // 14 illegal: dynamically sized type identifier
    n = $size(a, 2);                      // 15 illegal: dimension 2 is variable-sized (20.7.1)
    n = $size(a, 1);                      // 16 legal
    n = $size(a, 3);                      // 17 legal: fixed-size dimension
    n = $size(a[2], 1);                   // 18 legal
    n = $unpacked_dimensions(a);          // 19 legal
    n = $size(q);                         // 20 legal: a variable, not a type
  end
endmodule
