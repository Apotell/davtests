module top;
  int ia[];
  initial begin
    ia.sort with (item);    // control: legal for sort
    ia.reverse with (item); // 7.12.2: with clause on reverse is a compiler error
    ia.shuffle with (item); // 7.12.2: with clause on shuffle is a compiler error
  end
endmodule
