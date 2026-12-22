`default_nettype tri
`unconnected_drive pull1
`celldefine
module m0(input x);        // 4 control: tagged by the three directives
endmodule
`resetall
module m1(input x);        // 7 default state after `resetall
endmodule
