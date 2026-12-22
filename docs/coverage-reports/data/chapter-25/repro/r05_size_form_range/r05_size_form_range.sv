interface bus_if;
  logic v;
endinterface
module top;
  logic w [4];                   // 5 size form, variable
  logic x [0:3];                 // 6 control
  bus_if arr [4]();              // 7 size form, instance array
  bus_if arr2 [0:3]();           // 8 control
  virtual bus_if vifs [2];       // 9 size form, virtual interface array
  virtual bus_if vifs2 [0:1];    // 10 control
endmodule
