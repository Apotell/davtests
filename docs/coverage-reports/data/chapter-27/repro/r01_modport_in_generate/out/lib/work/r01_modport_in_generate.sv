interface bus;
  logic req;
  modport ok (input req);
  if (1) begin : g
    modport mp (input req);
  end
endinterface
