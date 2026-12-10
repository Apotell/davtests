module dut2 #() ();   

typedef struct packed {                             
  logic [5:0] q;
  logic [2:0] size;
} struct_typedef;
struct_typedef read_buf;                                                                                 
                                                                                                         
assign read_buf.q[1] = 1'b1;

wire [1:0] sz;
assign sz = read_buf.size[1:0];
                                                
endmodule

