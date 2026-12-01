// One localparam per reduction case (references and selects of parameters). Each case reduces the value
// of the localparam named after it. A case that is commented out says why: a disabled case, or not valid
// SystemVerilog.
module top;

  // ReduceRefObjResolvesConstant: a reference to an int parameter.
  localparam int a = 42;
  localparam ReduceRefObjResolvesConstant = a;

  // HierPathSimpleConstant: a hierarchical path to an int parameter. Not valid SystemVerilog: a value
  // parameter cannot be set to an expression with hierarchical names (Sec 6.20.2).
  // localparam int b = 10;
  // localparam HierPathSimpleConstant = top.b;

  // PartSelect_ConstantVector: disabled case.
  // localparam logic [7:0] vec_ps = 8'b10110011;
  // localparam PartSelect_ConstantVector = vec_ps[5:2];

  // IndexedPartSelect_ConstantVector: disabled case.
  // localparam logic [7:0] vec_ips = 8'b10110011;
  // localparam IndexedPartSelect_ConstantVector_Pos = vec_ips[2+:3];
  // localparam IndexedPartSelect_ConstantVector_Neg = vec_ips[5-:3];

  // VarSelect_Concat: disabled case. Element 1 of the operands
  // {10, 20, 30}; written here as an unpacked array of three ints.
  // localparam int vec_vs [3] = '{10, 20, 30};
  // localparam VarSelect_Concat = vec_vs[1];

  // BitSelect_LogicVector: bit 2 of a logic [7:0] parameter.
  localparam logic [7:0] vec_bs = 8'b10101010;
  localparam BitSelect_LogicVector = vec_bs[2];

endmodule
