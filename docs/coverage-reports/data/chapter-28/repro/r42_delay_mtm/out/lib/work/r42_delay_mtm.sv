module top;
  parameter min_hi = 97, typ_hi = 100, max_hi = 107;
  wire io1, io2, dir, o, a;
  bufif0 #(5:7:9, 8:10:12, 15:18:21) b1 (io1, io2, dir);
  bufif1 #(6:8:10, 5:7:9, 13:17:19) b2 (io2, io1, dir);
  and #(9:7:5) g1 (o, a, a);
  or #(min_hi:typ_hi:max_hi, 1) g2 (o, a, a);
endmodule
