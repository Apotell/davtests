module top;
  int arr[4];
  initial begin
    foreach (arr[i]) arr[i] = i;
    foreach (arr[j]) j = 2;
    foreach (arr[k]) k++;
  end
endmodule
