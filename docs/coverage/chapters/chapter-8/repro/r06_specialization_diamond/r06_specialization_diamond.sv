interface class IntfBase #(type T = int);
  pure virtual function bit funcBase();
endclass
interface class IntfExt1 extends IntfBase#(bit);
endclass
interface class IntfExt2 extends IntfBase#(logic);
endclass
interface class IntfBad extends IntfExt1, IntfExt2;
endclass
interface class IntfFinal extends IntfExt1, IntfExt2;
  typedef bit T;
  pure virtual function bit funcBase();
endclass
// line 8: illegal, T and funcBase come from two distinct specializations of IntfBase (8.26.6.3)
// line 10-12: control, legal: the LRM example that redeclares both names
