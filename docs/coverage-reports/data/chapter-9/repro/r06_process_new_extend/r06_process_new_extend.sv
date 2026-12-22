class myproc extends process;
endclass
module top;
  process p;
  initial begin
    p = new;
    p = process::self();
  end
endmodule
// line 1: illegal, the process class is extended (9.7)
// line 6: illegal, new called for a process object (9.7)
// line 7: control, legal: process::self()
