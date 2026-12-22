module top;
  task t1;
    fork
      #20;
      return;
    join_none
  endtask
  task t2;
    fork
      begin return; end
    join
  endtask
  task t3;
    #1;
    return;
  endtask
endmodule
// line 5: illegal, return inside a fork-join_none block (9.3.2)
// line 10: illegal, return inside a begin-end branch of a fork-join block (9.3.2)
// line 15: control, legal: return in a task outside any fork
