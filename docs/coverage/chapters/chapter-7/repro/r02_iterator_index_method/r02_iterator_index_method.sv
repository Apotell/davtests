module top;
  int arr[] = '{0, 1, 3, 3};
  int q[$];
  initial begin
    q = arr.find with (item == 1);          // control: item binds
    q = arr.find with (item == item.index); // 7.12.4 iterator index querying
  end
endmodule
