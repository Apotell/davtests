class c;
  rand int A[4];
  rand int B[2][3];
  constraint c1 { foreach (A[i, j]) A[i] > 0; }      // 4: error, more loop variables than dimensions
  constraint c2 { foreach (A[A]) A[A] > 0; }         // 5: error, loop variable named like the array
  constraint c3 { foreach (B[i, j]) B[i][j] < 9; }   // 6: legal (control)
endclass
