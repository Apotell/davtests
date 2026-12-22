class Base;
endclass
class Sub extends Base;
endclass
module top;
  Base b;
  Sub s;
  initial begin
    s = new;
    b = s;
    s = b;
    void'($cast(s, b));
  end
endmodule
// line 11: illegal, a superclass handle assigned directly to a subclass variable (8.16)
// line 10: control, legal: subclass handle to a superclass variable
// line 12: control, legal: $cast
