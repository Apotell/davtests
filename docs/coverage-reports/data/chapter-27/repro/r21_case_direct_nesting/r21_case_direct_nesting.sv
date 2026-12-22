module m #(parameter int P = 0, Q = 1) ();
  case (P)
    0:
      case (Q)
        0: begin : u logic a; end
        default: begin : u logic b; end
      endcase
    default: begin : u
      logic c;
    end
  endcase
endmodule
module m2 #(parameter int P = 0) ();
  case (P)
    0: if (P == 0) begin : v logic d; end
    default: begin : w logic e; end
  endcase
endmodule
