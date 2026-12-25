interface class IC;
endclass
class C implements IC;
endclass
module top;
  typedef struct { logic valid; bit [8:1] data; } MyType;
  typedef int dq_t[$];
  typedef bit [$bits(MyType):1] MyBits;   // 8 legal: elaboration-time constant
  MyBits b;
  int q[$];
  IC ic;
  function automatic dq_t fq();
    return q;
  endfunction
  localparam int PB = $bits(q);           // 15 illegal: q is not a fixed-size type
  int n;
  initial begin
    n = $bits(MyType);                    // 18 legal
    n = $bits(q);                         // 19 legal: 0 when empty
    n = $bits(dq_t);                      // 20 illegal: dynamically sized type identifier
    n = $bits(fq());                      // 21 illegal: function returns a dynamically sized type
    n = $bits(ic);                        // 22 illegal: object of an interface class type
  end
endmodule
