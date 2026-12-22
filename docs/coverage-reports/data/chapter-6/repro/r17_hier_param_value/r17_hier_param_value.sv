module m_spr;
  logic v;
endmodule
module top();
  m_spr u();
  parameter hp = u.v;
endmodule
