program prg #(parameter int N = 2) ();
  if (N == 2) begin : two
    int cnt;
  end
  for (genvar i = 0; i < N; i++) begin : each
    int v;
  end
  initial two.cnt = 0;
  $info("N is %0d", N);
endprogram
