module top;
  event done;
  task trigger(event ev);
    -> ev;
  endtask
  initial trigger(done);
endmodule
