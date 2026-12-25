module top;
  wire a1, a2, a3;
  wire [1:3] awire;
  logic b1, b2;
  logic [1:2] breg;
  wire w1, w2;
  logic [1:3] mem [1:2];
  logic [3:1] dmem [2:1];
  initial begin
    $async$and$array(mem, {a1, a2, a3}, {b1, b2}); // 10 legal
    $async$nand$plane(mem, awire, breg);           // 11 legal
    $sync$or$array(mem, awire, breg);              // 12 legal
    $sync$nor$plane(mem, awire, breg);             // 13 legal
    $async$and$array(mem, awire, {w1, w2});        // 14 illegal: output terms shall only be variables
    $async$or$array(dmem, awire, breg);            // 15 illegal: memory shall be in ascending order
  end
endmodule
