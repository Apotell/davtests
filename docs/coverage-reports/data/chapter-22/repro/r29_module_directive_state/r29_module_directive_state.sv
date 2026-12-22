`default_nettype tri
`unconnected_drive pull1
`celldefine
module a(input x);         // 4 tri, pull1, cell
endmodule
`default_nettype none
`unconnected_drive pull0
`endcelldefine
module b(input x);         // 9 none, pull0, not a cell
endmodule
`nounconnected_drive
module c(input x);         // 12 nounconnected_drive: default drive
endmodule
