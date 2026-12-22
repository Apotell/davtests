typedef interface class ihello;
class Hello implements ihello;
endclass
interface class ihello;
endclass
typedef interface class ifwd;
interface class iext extends ifwd;
endclass
interface class ifwd;
endclass
class Good implements ihello;
endclass
// line 2: illegal, a class implements a forward typedef for an interface class (8.26.4)
// line 7: illegal, an interface class extends a forward typedef of an interface class (8.26.4)
// line 11: control, legal: implements after the interface class is declared
