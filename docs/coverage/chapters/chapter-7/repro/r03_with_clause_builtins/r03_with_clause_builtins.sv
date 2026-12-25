module top;
  int IA[int], qi[$], A[];
  int s;
  initial begin
    qi = IA.find(x);
    qi = IA.find_index;
    A = A.map();
    s = A.sum(z);
    qi = IA.find with (item > 2);
    qi = IA.find(y) with (y > 2);
    A = A.map(e) with (e + 1);
    s = A.sum;
    s = A.sum(w) with (w * 2);
    qi = IA.unique;
  end
endmodule
