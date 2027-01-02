/*
:name: 20--argument-count-illegal
:description: Clause 20 system calls with fewer or more arguments than their syntax gives
:tags: 20.2 20.3 20.4.3 20.5 20.8.2 20.9 20.11 20.15
*/

// Every call below has fewer or more arguments than the syntax box or the
// prototype of its subclause gives. The argument count is written in the
// source, so each one is an error decidable without elaboration.
module top;
  real r, x;
  logic [7:0] v;
  int c, s;
  time t;
  initial begin
    $stop(1, 2);                 // Syntax 20-1: $stop [ ( n ) ]
    $exit(0);                    // Syntax 20-1: $exit [ ( ) ]
    t = $time(1);                // Syntax 20-2: $time
    $timeformat(-9, 3);          // Syntax 20-5: all four arguments or none
    c = $rtoi(1.0, 2.0);         // 20.5: integer $rtoi ( real_val )
    r = $sin(x, x);              // Table 20-4: $sin(x)
    r = $pow(x);                 // Table 20-4: $pow(x,y)
    c = $countbits(v);           // Syntax 20-10: $countbits ( expression , list_of_control_bits )
    c = $onehot(v, v);           // Syntax 20-10: $onehot ( expression )
    $assertcontrol();            // Syntax 20-12: $assertcontrol ( control_type ... )
    c = $q_full(1);              // 20.15: $q_full ( q_id , status )
    $q_initialize(1, 1, 10);     // 20.15: $q_initialize ( q_id , q_type , max_length , status )
  end
endmodule
