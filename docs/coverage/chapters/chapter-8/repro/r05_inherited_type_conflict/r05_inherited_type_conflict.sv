interface class ic1 #(type T = logic);
endclass
interface class ic2 #(type T = logic);
endclass
interface class ic3 #(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE);
endclass
interface class ic4 #(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE);
  typedef TYPE T;
endclass
// line 5: illegal, T is inherited from ic1 and from ic2 and ic3 does not redeclare it (8.26.6.2)
// line 7-8: control, legal: ic4 redeclares T
