module top;
  task automatic t(ref int x);
    fork
      x = 1;
    join_none
    fork
      automatic int y = x;
      begin
        $display(y);
      end
    join_none
  endtask
endmodule
// line 4: illegal, a ref formal argument used inside a fork-join_none block (9.3.2)
// line 7: control, legal: the ref argument in the initialization of a fork block_item_declaration
