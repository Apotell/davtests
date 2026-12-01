// One localparam per operator case. Each value is a constant expression over typed literal operands
// (casts, sized literals), so every operand carries its own data type (IEEE 1800-2023 Sec 6.24.1,
// 5.7.1). Increment and decrement (Sec 11.4.2) are not allowed in a constant expression on their own,
// so each of those cases is a constant function (Sec 13.4.3) applying the operator to a local variable.
// A case that is commented out says why: a disabled case, or not valid SystemVerilog.
module top;

  function automatic int f_UnaryTest_0135();
    int v = int'(10);
    return ++v;
  endfunction
  function automatic int f_UnaryTest_0136();
    int v = int'(-1);
    return ++v;
  endfunction
  function automatic int unsigned f_UnaryTest_0137();
    int unsigned v = unsigned'(int'(64'd4294967295));
    return ++v;
  endfunction
  function automatic longint f_UnaryTest_0138();
    longint v = longint'(64'd9223372036854775806);
    return ++v;
  endfunction
  function automatic longint f_UnaryTest_0139();
    longint v = longint'(-1);
    return ++v;
  endfunction
  function automatic longint unsigned f_UnaryTest_0140();
    longint unsigned v = unsigned'(longint'(64'd18446744073709551615));
    return ++v;
  endfunction
  function automatic int f_UnaryTest_0141();
    int v = int'(10);
    return --v;
  endfunction
  function automatic int f_UnaryTest_0142();
    int v = int'(0);
    return --v;
  endfunction
  function automatic int unsigned f_UnaryTest_0143();
    int unsigned v = unsigned'(int'(0));
    return --v;
  endfunction
  function automatic longint f_UnaryTest_0144();
    longint v = longint'(0);
    return --v;
  endfunction
  function automatic longint f_UnaryTest_0145();
    longint v = longint'(-64'd9223372036854775808);
    return --v;
  endfunction
  function automatic longint unsigned f_UnaryTest_0146();
    longint unsigned v = unsigned'(longint'(0));
    return --v;
  endfunction
  function automatic int f_UnaryTest_0147();
    int v = int'(5);
    return v++;
  endfunction
  function automatic int f_UnaryTest_0148();
    int v = int'(-1);
    return v++;
  endfunction
  function automatic int unsigned f_UnaryTest_0149();
    int unsigned v = unsigned'(int'(64'd4294967295));
    return v++;
  endfunction
  function automatic longint f_UnaryTest_0150();
    longint v = longint'(-1);
    return v++;
  endfunction
  function automatic longint unsigned f_UnaryTest_0151();
    longint unsigned v = unsigned'(longint'(64'd18446744073709551615));
    return v++;
  endfunction
  function automatic int f_UnaryTest_0152();
    int v = int'(5);
    return v--;
  endfunction
  function automatic int f_UnaryTest_0153();
    int v = int'(-1);
    return v--;
  endfunction
  function automatic int unsigned f_UnaryTest_0154();
    int unsigned v = unsigned'(int'(0));
    return v--;
  endfunction
  function automatic longint f_UnaryTest_0155();
    longint v = longint'(-5);
    return v--;
  endfunction
  function automatic longint unsigned f_UnaryTest_0156();
    longint unsigned v = unsigned'(longint'(0));
    return v--;
  endfunction
  function automatic real f_UnaryTest_0163();
    real v = 0.5;
    return ++v;
  endfunction
  function automatic real f_UnaryTest_0164();
    real v = (-0.5);
    return ++v;
  endfunction
  function automatic real f_UnaryTest_0165();
    real v = 0.5;
    return --v;
  endfunction
  function automatic real f_UnaryTest_0166();
    real v = (-0.5);
    return --v;
  endfunction
  function automatic logic [3:0] f_UnaryTest_0185_2();
    logic [3:0] v = 4'b1xz0;
    return ++v;
  endfunction
  function automatic logic [3:0] f_UnaryTest_0186_2();
    logic [3:0] v = 4'bzxzx;
    return v++;
  endfunction
  function automatic logic [3:0] f_UnaryTest_0187_2();
    logic [3:0] v = 4'bxx0z;
    return --v;
  endfunction
  function automatic logic [3:0] f_UnaryTest_0188_2();
    logic [3:0] v = 4'bzzz1;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0380();
    logic [1:0] v = 2'b00;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0381();
    logic [1:0] v = 2'b01;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0382();
    logic [1:0] v = 2'b10;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0383();
    logic [1:0] v = 2'b11;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0384();
    logic [1:0] v = 2'b0x;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0385();
    logic [1:0] v = 2'b0z;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0386();
    logic [1:0] v = 2'b1x;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0387();
    logic [1:0] v = 2'b1z;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0388();
    logic [1:0] v = 2'bx0;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0389();
    logic [1:0] v = 2'bx1;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0390();
    logic [1:0] v = 2'bxx;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0391();
    logic [1:0] v = 2'bxz;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0392();
    logic [1:0] v = 2'bz0;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0393();
    logic [1:0] v = 2'bz1;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0394();
    logic [1:0] v = 2'bzx;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0395();
    logic [1:0] v = 2'bzz;
    return ++v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0396();
    logic [1:0] v = 2'b00;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0397();
    logic [1:0] v = 2'b01;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0398();
    logic [1:0] v = 2'b10;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0399();
    logic [1:0] v = 2'b11;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0400();
    logic [1:0] v = 2'b0x;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0401();
    logic [1:0] v = 2'b0z;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0402();
    logic [1:0] v = 2'b1x;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0403();
    logic [1:0] v = 2'b1z;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0404();
    logic [1:0] v = 2'bx0;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0405();
    logic [1:0] v = 2'bx1;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0406();
    logic [1:0] v = 2'bxx;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0407();
    logic [1:0] v = 2'bxz;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0408();
    logic [1:0] v = 2'bz0;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0409();
    logic [1:0] v = 2'bz1;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0410();
    logic [1:0] v = 2'bzx;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0411();
    logic [1:0] v = 2'bzz;
    return v++;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0412();
    logic [1:0] v = 2'b00;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0413();
    logic [1:0] v = 2'b01;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0414();
    logic [1:0] v = 2'b10;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0415();
    logic [1:0] v = 2'b11;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0416();
    logic [1:0] v = 2'b0x;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0417();
    logic [1:0] v = 2'b0z;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0418();
    logic [1:0] v = 2'b1x;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0419();
    logic [1:0] v = 2'b1z;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0420();
    logic [1:0] v = 2'bx0;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0421();
    logic [1:0] v = 2'bx1;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0422();
    logic [1:0] v = 2'bxx;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0423();
    logic [1:0] v = 2'bxz;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0424();
    logic [1:0] v = 2'bz0;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0425();
    logic [1:0] v = 2'bz1;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0426();
    logic [1:0] v = 2'bzx;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0427();
    logic [1:0] v = 2'bzz;
    return --v;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0428();
    logic [1:0] v = 2'b00;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0429();
    logic [1:0] v = 2'b01;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0430();
    logic [1:0] v = 2'b10;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0431();
    logic [1:0] v = 2'b11;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0432();
    logic [1:0] v = 2'b0x;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0433();
    logic [1:0] v = 2'b0z;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0434();
    logic [1:0] v = 2'b1x;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0435();
    logic [1:0] v = 2'b1z;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0436();
    logic [1:0] v = 2'bx0;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0437();
    logic [1:0] v = 2'bx1;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0438();
    logic [1:0] v = 2'bxx;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0439();
    logic [1:0] v = 2'bxz;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0440();
    logic [1:0] v = 2'bz0;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0441();
    logic [1:0] v = 2'bz1;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0442();
    logic [1:0] v = 2'bzx;
    return v--;
  endfunction
  function automatic logic [1:0] f_UnaryTest_0443();
    logic [1:0] v = 2'bzz;
    return v--;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0484();
    logic [0:0] v = 1'b0;
    return ++v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0485();
    logic [0:0] v = 1'b1;
    return ++v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0486();
    logic [0:0] v = 1'bx;
    return ++v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0487();
    logic [0:0] v = 1'bz;
    return ++v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0488();
    logic [0:0] v = 1'b0;
    return v++;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0489();
    logic [0:0] v = 1'b1;
    return v++;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0490();
    logic [0:0] v = 1'bx;
    return v++;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0491();
    logic [0:0] v = 1'bz;
    return v++;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0492();
    logic [0:0] v = 1'b0;
    return --v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0493();
    logic [0:0] v = 1'b1;
    return --v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0494();
    logic [0:0] v = 1'bx;
    return --v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0495();
    logic [0:0] v = 1'bz;
    return --v;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0496();
    logic [0:0] v = 1'b0;
    return v--;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0497();
    logic [0:0] v = 1'b1;
    return v--;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0498();
    logic [0:0] v = 1'bx;
    return v--;
  endfunction
  function automatic logic [0:0] f_UnaryTest_0499();
    logic [0:0] v = 1'bz;
    return v--;
  endfunction

  localparam UnaryTest_0001       = -(int'(10));
  localparam UnaryTest_0002       = -(unsigned'(int'(20)));
  localparam UnaryTest_0003       = -(unsigned'(int'(1)));
  localparam UnaryTest_0004       = -(unsigned'(int'(64'd4294967295)));
  localparam UnaryTest_0005       = -(unsigned'(int'(0)));
  localparam UnaryTest_0006       = -(int'(0));
  localparam UnaryTest_0007       = -(longint'(30));
  localparam UnaryTest_0008       = -(unsigned'(longint'(40)));
  localparam UnaryTest_0009       = -(unsigned'(longint'(1)));
  localparam UnaryTest_0010       = -(unsigned'(longint'(255)));
  localparam UnaryTest_0011       = -(shortint'(32767));
  localparam UnaryTest_0012       = -(unsigned'(shortint'(1)));
  localparam UnaryTest_0013       = -(unsigned'(byte'(1)));
  localparam UnaryTest_0014       = -(byte'(127));
  localparam UnaryTest_0015       = -(integer'(32'sb01111111111111111111111111111111));
  localparam UnaryTest_0016       = -(3.14159);
  localparam UnaryTest_0017       = -(shortreal'(0.5));
  localparam UnaryTest_0018       = -(time'(1));
  localparam UnaryTest_0019       = -(32'sb00000000000000000000000000000101);
  localparam UnaryTest_0020       = -(32'b11111111111111111111111111111111);
  localparam UnaryTest_0021       = -(8'sb00001111);
  localparam UnaryTest_0022       = -(32'b11111111111111111111111111111111);
  localparam UnaryTest_0023       = -(longint'(64'd9223372036854775807));
  localparam UnaryTest_0024       = +(int'(10));
  localparam UnaryTest_0025       = +(int'(-10));
  localparam UnaryTest_0026       = +(unsigned'(int'(20)));
  localparam UnaryTest_0027       = +(unsigned'(int'(64'd4294967295)));
  localparam UnaryTest_0028       = +(longint'(30));
  localparam UnaryTest_0029       = +(longint'(-30));
  localparam UnaryTest_0030       = +(unsigned'(longint'(40)));
  localparam UnaryTest_0031       = +(unsigned'(longint'(64'd18446744073709551615)));
  localparam UnaryTest_0032       = +(shortint'(32767));
  localparam UnaryTest_0033       = +(shortint'(-32767));
  localparam UnaryTest_0034       = +(unsigned'(shortint'(65535)));
  localparam UnaryTest_0035       = +(byte'(127));
  localparam UnaryTest_0036       = +(byte'(-127));
  localparam UnaryTest_0037       = +(unsigned'(byte'(255)));
  localparam UnaryTest_0038       = +(integer'(32'sb01111111111111111111111111111111));
  localparam UnaryTest_0039       = +(integer'(32'sb10000000000000000000000000000001));
  localparam UnaryTest_0040       = +(8'sb00000101);
  localparam UnaryTest_0041       = +(12'sb000000011111);
  localparam UnaryTest_0042       = +(32'b11111111111111111111111111111111);
  localparam UnaryTest_0043       = +(3.14159);
  localparam UnaryTest_0044       = +((-3.14159));
  localparam UnaryTest_0045       = +(shortreal'(0.5));
  localparam UnaryTest_0046       = +(shortreal'((-0.5)));
  localparam UnaryTest_0047       = +(time'(1));
  localparam UnaryTest_0048       = +(time'(64'd18446744073709551615));
  localparam UnaryTest_0049       = !(int'(0));
  localparam UnaryTest_0050       = !(int'(5));
  localparam UnaryTest_0051       = !(unsigned'(int'(0)));
  localparam UnaryTest_0052       = !(unsigned'(int'(100)));
  localparam UnaryTest_0053       = !(longint'(0));
  localparam UnaryTest_0054       = !(longint'(123));
  localparam UnaryTest_0055       = !(unsigned'(longint'(0)));
  localparam UnaryTest_0056       = !(unsigned'(longint'(64'd18446744073709551615)));
  localparam UnaryTest_0057       = !(shortint'(0));
  localparam UnaryTest_0058       = !(shortint'(-5));
  localparam UnaryTest_0059       = !(byte'(0));
  localparam UnaryTest_0060       = !(byte'(100));
  localparam UnaryTest_0061       = !(integer'(1'sb0));
  localparam UnaryTest_0062       = !(integer'(8'sb01100011));
  localparam UnaryTest_0063       = !(8'sb00000000);
  localparam UnaryTest_0064       = !(8'sb00000101);
  localparam UnaryTest_0065       = !(32'b00000000000000000000000000000000);
  localparam UnaryTest_0066       = !(32'b00000000000000000000000011111111);
  localparam UnaryTest_0067       = !(0.0);
  localparam UnaryTest_0068       = !(3.14);
  localparam UnaryTest_0069       = !((-2.71));
  localparam UnaryTest_0070       = !(shortreal'(0.0));
  localparam UnaryTest_0071       = !(shortreal'(0.5));
  localparam UnaryTest_0072       = !(shortreal'((-0.5)));
  localparam UnaryTest_0073       = !(time'(0));
  localparam UnaryTest_0074       = !(time'(100));
  localparam UnaryTest_0075       = ~(int'(5));
  localparam UnaryTest_0076       = ~(unsigned'(int'(5)));
  localparam UnaryTest_0077       = ~(int'(0));
  localparam UnaryTest_0078       = ~(unsigned'(int'(0)));
  localparam UnaryTest_0079       = ~(int'(-5));
  localparam UnaryTest_0080       = ~(unsigned'(int'(-5)));
  localparam UnaryTest_0081       = ~(longint'(5));
  localparam UnaryTest_0082       = ~(unsigned'(longint'(5)));
  localparam UnaryTest_0083       = ~(longint'(0));
  localparam UnaryTest_0084       = ~(unsigned'(longint'(0)));
  localparam UnaryTest_0085       = ~(longint'(-5));
  localparam UnaryTest_0086       = ~(unsigned'(longint'(-5)));
  localparam UnaryTest_0087       = ~(shortint'(5));
  localparam UnaryTest_0088       = ~(unsigned'(shortint'(5)));
  localparam UnaryTest_0089       = ~(shortint'(-5));
  localparam UnaryTest_0090       = ~(unsigned'(shortint'(-5)));
  localparam UnaryTest_0091       = ~(shortint'(0));
  localparam UnaryTest_0092       = ~(unsigned'(shortint'(0)));
  localparam UnaryTest_0093       = ~(byte'(5));
  localparam UnaryTest_0094       = ~(unsigned'(byte'(5)));
  localparam UnaryTest_0095       = ~(byte'(-5));
  localparam UnaryTest_0096       = ~(unsigned'(byte'(-5)));
  localparam UnaryTest_0097       = ~(byte'(0));
  localparam UnaryTest_0098       = ~(unsigned'(byte'(0)));
  localparam UnaryTest_0099       = ~(integer'(8'sb00000101));
  localparam UnaryTest_0102       = ~(unsigned'(integer'(32'b11111111111111111111111111111011)));
  localparam UnaryTest_0103       = ~(8'sb00000101);
  localparam UnaryTest_0104       = ~(8'sb11111010);
  localparam UnaryTest_0106       = ~(8'b11111011);
  localparam UnaryTest_0108       = ~(time'(5));
  localparam UnaryTest_0110       = ~(time'(-5));
  localparam UnaryTest_0111       = &(int'(-1));
  localparam UnaryTest_0112       = &(int'(-5));
  localparam UnaryTest_0113       = &(int'(0));
  localparam UnaryTest_0114       = &(longint'(-1));
  localparam UnaryTest_0115       = &(shortint'(32767));
  localparam UnaryTest_0116       = &(byte'(-1));
  localparam UnaryTest_0117       = |(int'(-1));
  localparam UnaryTest_0118       = |(int'(-5));
  localparam UnaryTest_0119       = |(int'(0));
  localparam UnaryTest_0120       = |(8'sb00000000);
  localparam UnaryTest_0121       = |(8'sb00000101);
  localparam UnaryTest_0122       = ~&(int'(-1));
  localparam UnaryTest_0123       = ~&(int'(-5));
  localparam UnaryTest_0124       = ~&(shortint'(0));
  localparam UnaryTest_0125       = ~|(int'(0));
  localparam UnaryTest_0126       = ~|(int'(5));
  localparam UnaryTest_0127       = ~|(1'b0);
  localparam UnaryTest_0128       = ^(int'(-1));
  localparam UnaryTest_0129       = ^(int'(-5));
  localparam UnaryTest_0130       = ^(int'(7));
  localparam UnaryTest_0131       = ^(shortint'(5));
  localparam UnaryTest_0132       = ~^(int'(-1));
  localparam UnaryTest_0133       = ~^(int'(-5));
  localparam UnaryTest_0134       = ~^(shortint'(5));
  localparam UnaryTest_0135       = f_UnaryTest_0135();
  localparam UnaryTest_0136       = f_UnaryTest_0136();
  localparam UnaryTest_0137       = f_UnaryTest_0137();
  localparam UnaryTest_0138       = f_UnaryTest_0138();
  localparam UnaryTest_0139       = f_UnaryTest_0139();
  localparam UnaryTest_0140       = f_UnaryTest_0140();
  localparam UnaryTest_0141       = f_UnaryTest_0141();
  localparam UnaryTest_0142       = f_UnaryTest_0142();
  localparam UnaryTest_0143       = f_UnaryTest_0143();
  localparam UnaryTest_0144       = f_UnaryTest_0144();
  localparam UnaryTest_0145       = f_UnaryTest_0145();
  localparam UnaryTest_0146       = f_UnaryTest_0146();
  localparam UnaryTest_0147       = f_UnaryTest_0147();
  localparam UnaryTest_0148       = f_UnaryTest_0148();
  localparam UnaryTest_0149       = f_UnaryTest_0149();
  localparam UnaryTest_0150       = f_UnaryTest_0150();
  localparam UnaryTest_0151       = f_UnaryTest_0151();
  localparam UnaryTest_0152       = f_UnaryTest_0152();
  localparam UnaryTest_0153       = f_UnaryTest_0153();
  localparam UnaryTest_0154       = f_UnaryTest_0154();
  localparam UnaryTest_0155       = f_UnaryTest_0155();
  localparam UnaryTest_0156       = f_UnaryTest_0156();
  localparam UnaryTest_0163       = f_UnaryTest_0163();
  localparam UnaryTest_0164       = f_UnaryTest_0164();
  localparam UnaryTest_0165       = f_UnaryTest_0165();
  localparam UnaryTest_0166       = f_UnaryTest_0166();
  localparam UnaryTest_0167       = -(4'bx1z0);
  localparam UnaryTest_0168       = -(4'bzzzz);
  localparam UnaryTest_0169       = -(4'bxx11);
  localparam UnaryTest_0170       = -(unsigned'(integer'(4'bzx01)));
  localparam UnaryTest_0171       = -(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0172       = -(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0173       = +(4'bx1z0);
  localparam UnaryTest_0174       = +(4'bzzzz);
  localparam UnaryTest_0175       = +(4'bxx11);
  localparam UnaryTest_0176       = +(unsigned'(integer'(4'bzx01)));
  localparam UnaryTest_0178       = +(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0179       = +(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0180       = !(4'bx1z0);
  localparam UnaryTest_0181       = !(4'bzzzz);
  localparam UnaryTest_0182       = !(4'bxx11);
  localparam UnaryTest_0183       = !(unsigned'(integer'(4'bzx01)));
  localparam UnaryTest_0184       = !(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0185       = !(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0186       = ~(4'b1x0z);
  localparam UnaryTest_0187       = !(4'bxxxz);
  localparam UnaryTest_0188       = &(4'bxx11);
  localparam UnaryTest_0189       = ~|(4'b00xz);
  localparam UnaryTest_0184_2     = ~^(4'b1zx0);
  localparam UnaryTest_0185_2     = f_UnaryTest_0185_2();
  localparam UnaryTest_0186_2     = f_UnaryTest_0186_2();
  localparam UnaryTest_0187_2     = f_UnaryTest_0187_2();
  localparam UnaryTest_0188_2     = f_UnaryTest_0188_2();
  localparam UnaryTest_0189_2     = ~(4'bx000);
  localparam UnaryTest_0190       = ~(4'b111x);
  localparam UnaryTest_0191       = ~(4'b111z);
  localparam UnaryTest_0192       = ~(4'b000z);
  localparam UnaryTest_0193       = &(4'bx000);
  localparam UnaryTest_0194       = &(4'b111x);
  localparam UnaryTest_0195       = &(4'b111z);
  localparam UnaryTest_0196       = &(4'b000z);
  localparam UnaryTest_0197       = |(4'bx000);
  localparam UnaryTest_0198       = |(4'b111x);
  localparam UnaryTest_0199       = |(4'b111z);
  localparam UnaryTest_0200       = ~(unsigned'(integer'(4'bx000)));
  localparam UnaryTest_0201       = ~(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0202       = ~(unsigned'(integer'(4'b111z)));
  localparam UnaryTest_0203       = ~(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0204       = &(unsigned'(integer'(4'bx000)));
  localparam UnaryTest_0205       = &(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0206       = &(unsigned'(integer'(4'b111z)));
  localparam UnaryTest_0207       = &(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0208       = |(unsigned'(integer'(4'bx000)));
  localparam UnaryTest_0209       = |(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0210       = |(unsigned'(integer'(4'b111z)));
  localparam UnaryTest_0211       = |(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0212       = ^(unsigned'(integer'(4'bx000)));
  localparam UnaryTest_0213       = ^(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0214       = ^(unsigned'(integer'(4'b111z)));
  localparam UnaryTest_0215       = ^(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0216       = ~&(unsigned'(integer'(4'bx000)));
  localparam UnaryTest_0217       = ~|(unsigned'(integer'(4'b111x)));
  localparam UnaryTest_0218       = ~^(unsigned'(integer'(4'b111z)));
  localparam UnaryTest_0219       = ~&(unsigned'(integer'(4'b000z)));
  localparam UnaryTest_0220       = !(2'b00);
  localparam UnaryTest_0221       = !(2'b01);
  localparam UnaryTest_0222       = !(2'b10);
  localparam UnaryTest_0223       = !(2'b11);
  localparam UnaryTest_0224       = !(2'b0x);
  localparam UnaryTest_0225       = !(2'b0z);
  localparam UnaryTest_0226       = !(2'b1x);
  localparam UnaryTest_0227       = !(2'b1z);
  localparam UnaryTest_0228       = !(2'bx0);
  localparam UnaryTest_0229       = !(2'bx1);
  localparam UnaryTest_0230       = !(2'bxx);
  localparam UnaryTest_0231       = !(2'bxz);
  localparam UnaryTest_0232       = !(2'bz0);
  localparam UnaryTest_0233       = !(2'bz1);
  localparam UnaryTest_0234       = !(2'bzx);
  localparam UnaryTest_0235       = !(2'bzz);
  localparam UnaryTest_0236       = ~(2'b00);
  localparam UnaryTest_0237       = ~(2'b01);
  localparam UnaryTest_0238       = ~(2'b10);
  localparam UnaryTest_0239       = ~(2'b11);
  localparam UnaryTest_0240       = ~(2'b0x);
  localparam UnaryTest_0241       = ~(2'b0z);
  localparam UnaryTest_0242       = ~(2'b1x);
  localparam UnaryTest_0243       = ~(2'b1z);
  localparam UnaryTest_0244       = ~(2'bx0);
  localparam UnaryTest_0245       = ~(2'bx1);
  localparam UnaryTest_0246       = ~(2'bxx);
  localparam UnaryTest_0247       = ~(2'bxz);
  localparam UnaryTest_0248       = ~(2'bz0);
  localparam UnaryTest_0249       = ~(2'bz1);
  localparam UnaryTest_0250       = ~(2'bzx);
  localparam UnaryTest_0251       = ~(2'bzz);
  localparam UnaryTest_0252       = +(2'b00);
  localparam UnaryTest_0253       = +(2'b01);
  localparam UnaryTest_0254       = +(2'b10);
  localparam UnaryTest_0255       = +(2'b11);
  localparam UnaryTest_0256       = +(2'b0x);
  localparam UnaryTest_0257       = +(2'b0z);
  localparam UnaryTest_0258       = +(2'b1x);
  localparam UnaryTest_0259       = +(2'b1z);
  localparam UnaryTest_0260       = +(2'bx0);
  localparam UnaryTest_0261       = +(2'bx1);
  localparam UnaryTest_0262       = +(2'bxx);
  localparam UnaryTest_0263       = +(2'bxz);
  localparam UnaryTest_0264       = +(2'bz0);
  localparam UnaryTest_0265       = +(2'bz1);
  localparam UnaryTest_0266       = +(2'bzx);
  localparam UnaryTest_0267       = +(2'bzz);
  localparam UnaryTest_0268       = -(2'b00);
  localparam UnaryTest_0269       = -(2'b01);
  localparam UnaryTest_0270       = -(2'b10);
  localparam UnaryTest_0271       = -(2'b11);
  localparam UnaryTest_0272       = -(2'b0x);
  localparam UnaryTest_0273       = -(2'b0z);
  localparam UnaryTest_0274       = -(2'b1x);
  localparam UnaryTest_0275       = -(2'b1z);
  localparam UnaryTest_0276       = -(2'bx0);
  localparam UnaryTest_0277       = -(2'bx1);
  localparam UnaryTest_0278       = -(2'bxx);
  localparam UnaryTest_0279       = -(2'bxz);
  localparam UnaryTest_0280       = -(2'bz0);
  localparam UnaryTest_0281       = -(2'bz1);
  localparam UnaryTest_0282       = -(2'bzx);
  localparam UnaryTest_0283       = -(2'bzz);
  localparam UnaryTest_0284       = &(2'b00);
  localparam UnaryTest_0285       = &(2'b01);
  localparam UnaryTest_0286       = &(2'b10);
  localparam UnaryTest_0287       = &(2'b11);
  localparam UnaryTest_0288       = &(2'b0x);
  localparam UnaryTest_0289       = &(2'b0z);
  localparam UnaryTest_0290       = &(2'b1x);
  localparam UnaryTest_0291       = &(2'b1z);
  localparam UnaryTest_0292       = &(2'bx0);
  localparam UnaryTest_0293       = &(2'bx1);
  localparam UnaryTest_0294       = &(2'bxx);
  localparam UnaryTest_0295       = &(2'bxz);
  localparam UnaryTest_0296       = &(2'bz0);
  localparam UnaryTest_0297       = &(2'bz1);
  localparam UnaryTest_0298       = &(2'bzx);
  localparam UnaryTest_0299       = &(2'bzz);
  localparam UnaryTest_0300       = ~&(2'b00);
  localparam UnaryTest_0301       = ~&(2'b01);
  localparam UnaryTest_0302       = ~&(2'b10);
  localparam UnaryTest_0303       = ~&(2'b11);
  localparam UnaryTest_0304       = ~&(2'b0x);
  localparam UnaryTest_0305       = ~&(2'b0z);
  localparam UnaryTest_0306       = ~&(2'b1x);
  localparam UnaryTest_0307       = ~&(2'b1z);
  localparam UnaryTest_0308       = ~&(2'bx0);
  localparam UnaryTest_0309       = ~&(2'bx1);
  localparam UnaryTest_0310       = ~&(2'bxx);
  localparam UnaryTest_0311       = ~&(2'bxz);
  localparam UnaryTest_0312       = ~&(2'bz0);
  localparam UnaryTest_0313       = ~&(2'bz1);
  localparam UnaryTest_0314       = ~&(2'bzx);
  localparam UnaryTest_0315       = ~&(2'bzz);
  localparam UnaryTest_0316       = |(2'b00);
  localparam UnaryTest_0317       = |(2'b01);
  localparam UnaryTest_0318       = |(2'b10);
  localparam UnaryTest_0319       = |(2'b11);
  localparam UnaryTest_0320       = |(2'b0x);
  localparam UnaryTest_0321       = |(2'b0z);
  localparam UnaryTest_0322       = |(2'b1x);
  localparam UnaryTest_0323       = |(2'b1z);
  localparam UnaryTest_0324       = |(2'bx0);
  localparam UnaryTest_0325       = |(2'bx1);
  localparam UnaryTest_0326       = |(2'bxx);
  localparam UnaryTest_0327       = |(2'bxz);
  localparam UnaryTest_0328       = |(2'bz0);
  localparam UnaryTest_0329       = |(2'bz1);
  localparam UnaryTest_0330       = |(2'bzx);
  localparam UnaryTest_0331       = |(2'bzz);
  localparam UnaryTest_0332       = ~|(2'b00);
  localparam UnaryTest_0333       = ~|(2'b01);
  localparam UnaryTest_0334       = ~|(2'b10);
  localparam UnaryTest_0335       = ~|(2'b11);
  localparam UnaryTest_0336       = ~|(2'b0x);
  localparam UnaryTest_0337       = ~|(2'b0z);
  localparam UnaryTest_0338       = ~|(2'b1x);
  localparam UnaryTest_0339       = ~|(2'b1z);
  localparam UnaryTest_0340       = ~|(2'bx0);
  localparam UnaryTest_0341       = ~|(2'bx1);
  localparam UnaryTest_0342       = ~|(2'bxx);
  localparam UnaryTest_0343       = ~|(2'bxz);
  localparam UnaryTest_0344       = ~|(2'bz0);
  localparam UnaryTest_0345       = ~|(2'bz1);
  localparam UnaryTest_0346       = ~|(2'bzx);
  localparam UnaryTest_0347       = ~|(2'bzz);
  localparam UnaryTest_0348       = ^(2'b00);
  localparam UnaryTest_0349       = ^(2'b01);
  localparam UnaryTest_0350       = ^(2'b10);
  localparam UnaryTest_0351       = ^(2'b11);
  localparam UnaryTest_0352       = ^(2'b0x);
  localparam UnaryTest_0353       = ^(2'b0z);
  localparam UnaryTest_0354       = ^(2'b1x);
  localparam UnaryTest_0355       = ^(2'b1z);
  localparam UnaryTest_0356       = ^(2'bx0);
  localparam UnaryTest_0357       = ^(2'bx1);
  localparam UnaryTest_0358       = ^(2'bxx);
  localparam UnaryTest_0359       = ^(2'bxz);
  localparam UnaryTest_0360       = ^(2'bz0);
  localparam UnaryTest_0361       = ^(2'bz1);
  localparam UnaryTest_0362       = ^(2'bzx);
  localparam UnaryTest_0363       = ^(2'bzz);
  localparam UnaryTest_0364       = ~^(2'b00);
  localparam UnaryTest_0365       = ~^(2'b01);
  localparam UnaryTest_0366       = ~^(2'b10);
  localparam UnaryTest_0367       = ~^(2'b11);
  localparam UnaryTest_0368       = ~^(2'b0x);
  localparam UnaryTest_0369       = ~^(2'b0z);
  localparam UnaryTest_0370       = ~^(2'b1x);
  localparam UnaryTest_0371       = ~^(2'b1z);
  localparam UnaryTest_0372       = ~^(2'bx0);
  localparam UnaryTest_0373       = ~^(2'bx1);
  localparam UnaryTest_0374       = ~^(2'bxx);
  localparam UnaryTest_0375       = ~^(2'bxz);
  localparam UnaryTest_0376       = ~^(2'bz0);
  localparam UnaryTest_0377       = ~^(2'bz1);
  localparam UnaryTest_0378       = ~^(2'bzx);
  localparam UnaryTest_0379       = ~^(2'bzz);
  localparam UnaryTest_0380       = f_UnaryTest_0380();
  localparam UnaryTest_0381       = f_UnaryTest_0381();
  localparam UnaryTest_0382       = f_UnaryTest_0382();
  localparam UnaryTest_0383       = f_UnaryTest_0383();
  localparam UnaryTest_0384       = f_UnaryTest_0384();
  localparam UnaryTest_0385       = f_UnaryTest_0385();
  localparam UnaryTest_0386       = f_UnaryTest_0386();
  localparam UnaryTest_0387       = f_UnaryTest_0387();
  localparam UnaryTest_0388       = f_UnaryTest_0388();
  localparam UnaryTest_0389       = f_UnaryTest_0389();
  localparam UnaryTest_0390       = f_UnaryTest_0390();
  localparam UnaryTest_0391       = f_UnaryTest_0391();
  localparam UnaryTest_0392       = f_UnaryTest_0392();
  localparam UnaryTest_0393       = f_UnaryTest_0393();
  localparam UnaryTest_0394       = f_UnaryTest_0394();
  localparam UnaryTest_0395       = f_UnaryTest_0395();
  localparam UnaryTest_0396       = f_UnaryTest_0396();
  localparam UnaryTest_0397       = f_UnaryTest_0397();
  localparam UnaryTest_0398       = f_UnaryTest_0398();
  localparam UnaryTest_0399       = f_UnaryTest_0399();
  localparam UnaryTest_0400       = f_UnaryTest_0400();
  localparam UnaryTest_0401       = f_UnaryTest_0401();
  localparam UnaryTest_0402       = f_UnaryTest_0402();
  localparam UnaryTest_0403       = f_UnaryTest_0403();
  localparam UnaryTest_0404       = f_UnaryTest_0404();
  localparam UnaryTest_0405       = f_UnaryTest_0405();
  localparam UnaryTest_0406       = f_UnaryTest_0406();
  localparam UnaryTest_0407       = f_UnaryTest_0407();
  localparam UnaryTest_0408       = f_UnaryTest_0408();
  localparam UnaryTest_0409       = f_UnaryTest_0409();
  localparam UnaryTest_0410       = f_UnaryTest_0410();
  localparam UnaryTest_0411       = f_UnaryTest_0411();
  localparam UnaryTest_0412       = f_UnaryTest_0412();
  localparam UnaryTest_0413       = f_UnaryTest_0413();
  localparam UnaryTest_0414       = f_UnaryTest_0414();
  localparam UnaryTest_0415       = f_UnaryTest_0415();
  localparam UnaryTest_0416       = f_UnaryTest_0416();
  localparam UnaryTest_0417       = f_UnaryTest_0417();
  localparam UnaryTest_0418       = f_UnaryTest_0418();
  localparam UnaryTest_0419       = f_UnaryTest_0419();
  localparam UnaryTest_0420       = f_UnaryTest_0420();
  localparam UnaryTest_0421       = f_UnaryTest_0421();
  localparam UnaryTest_0422       = f_UnaryTest_0422();
  localparam UnaryTest_0423       = f_UnaryTest_0423();
  localparam UnaryTest_0424       = f_UnaryTest_0424();
  localparam UnaryTest_0425       = f_UnaryTest_0425();
  localparam UnaryTest_0426       = f_UnaryTest_0426();
  localparam UnaryTest_0427       = f_UnaryTest_0427();
  localparam UnaryTest_0428       = f_UnaryTest_0428();
  localparam UnaryTest_0429       = f_UnaryTest_0429();
  localparam UnaryTest_0430       = f_UnaryTest_0430();
  localparam UnaryTest_0431       = f_UnaryTest_0431();
  localparam UnaryTest_0432       = f_UnaryTest_0432();
  localparam UnaryTest_0433       = f_UnaryTest_0433();
  localparam UnaryTest_0434       = f_UnaryTest_0434();
  localparam UnaryTest_0435       = f_UnaryTest_0435();
  localparam UnaryTest_0436       = f_UnaryTest_0436();
  localparam UnaryTest_0437       = f_UnaryTest_0437();
  localparam UnaryTest_0438       = f_UnaryTest_0438();
  localparam UnaryTest_0439       = f_UnaryTest_0439();
  localparam UnaryTest_0440       = f_UnaryTest_0440();
  localparam UnaryTest_0441       = f_UnaryTest_0441();
  localparam UnaryTest_0442       = f_UnaryTest_0442();
  localparam UnaryTest_0443       = f_UnaryTest_0443();
  localparam UnaryTest_0444       = !(1'b0);
  localparam UnaryTest_0445       = !(1'b1);
  localparam UnaryTest_0446       = !(1'bx);
  localparam UnaryTest_0447       = !(1'bz);
  localparam UnaryTest_0448       = ~(1'b0);
  localparam UnaryTest_0449       = ~(1'b1);
  localparam UnaryTest_0450       = ~(1'bx);
  localparam UnaryTest_0451       = ~(1'bz);
  localparam UnaryTest_0452       = +(1'b0);
  localparam UnaryTest_0453       = +(1'b1);
  localparam UnaryTest_0454       = +(1'bx);
  localparam UnaryTest_0455       = +(1'bz);
  localparam UnaryTest_0456       = -(1'b0);
  localparam UnaryTest_0457       = -(1'b1);
  localparam UnaryTest_0458       = -(1'bx);
  localparam UnaryTest_0459       = -(1'bz);
  localparam UnaryTest_0460       = &(1'b0);
  localparam UnaryTest_0461       = &(1'b1);
  localparam UnaryTest_0462       = &(1'bx);
  localparam UnaryTest_0463       = &(1'bz);
  localparam UnaryTest_0464       = ~&(1'b0);
  localparam UnaryTest_0465       = ~&(1'b1);
  localparam UnaryTest_0466       = ~&(1'bx);
  localparam UnaryTest_0467       = ~&(1'bz);
  localparam UnaryTest_0468       = |(1'b0);
  localparam UnaryTest_0469       = |(1'b1);
  localparam UnaryTest_0470       = |(1'bx);
  localparam UnaryTest_0471       = |(1'bz);
  localparam UnaryTest_0472       = ~|(1'b0);
  localparam UnaryTest_0473       = ~|(1'b1);
  localparam UnaryTest_0474       = ~|(1'bx);
  localparam UnaryTest_0475       = ~|(1'bz);
  localparam UnaryTest_0476       = ^(1'b0);
  localparam UnaryTest_0477       = ^(1'b1);
  localparam UnaryTest_0478       = ^(1'bx);
  localparam UnaryTest_0479       = ^(1'bz);
  localparam UnaryTest_0480       = ~^(1'b0);
  localparam UnaryTest_0481       = ~^(1'b1);
  localparam UnaryTest_0482       = ~^(1'bx);
  localparam UnaryTest_0483       = ~^(1'bz);
  localparam UnaryTest_0484       = f_UnaryTest_0484();
  localparam UnaryTest_0485       = f_UnaryTest_0485();
  localparam UnaryTest_0486       = f_UnaryTest_0486();
  localparam UnaryTest_0487       = f_UnaryTest_0487();
  localparam UnaryTest_0488       = f_UnaryTest_0488();
  localparam UnaryTest_0489       = f_UnaryTest_0489();
  localparam UnaryTest_0490       = f_UnaryTest_0490();
  localparam UnaryTest_0491       = f_UnaryTest_0491();
  localparam UnaryTest_0492       = f_UnaryTest_0492();
  localparam UnaryTest_0493       = f_UnaryTest_0493();
  localparam UnaryTest_0494       = f_UnaryTest_0494();
  localparam UnaryTest_0495       = f_UnaryTest_0495();
  localparam UnaryTest_0496       = f_UnaryTest_0496();
  localparam UnaryTest_0497       = f_UnaryTest_0497();
  localparam UnaryTest_0498       = f_UnaryTest_0498();
  localparam UnaryTest_0499       = f_UnaryTest_0499();
  // localparam UnaryTest_0186       = ~(4'b1x0z);  // disabled case
  localparam PromotionTest_0001   = (int'(123456789)) + (int'(123456789));
  localparam PromotionTest_0002   = (int'(123456789)) + (longint'(64'd9876543210123));
  localparam PromotionTest_0003   = (int'(123456789)) + (shortint'(12345));
  localparam PromotionTest_0004   = (int'(123456789)) + (12345.1);
  localparam PromotionTest_0005   = (int'(123456)) + (shortreal'(1.5));
  localparam PromotionTest_0006   = (int'(123456789)) + (1'sb1);
  localparam PromotionTest_0007   = (int'(1)) + (integer'(1'sb1));
  localparam PromotionTest_0008   = (int'(123456789)) + (byte'(100));
  localparam PromotionTest_0009   = (longint'(64'd9876543210123)) + (int'(123456789));
  localparam PromotionTest_0010   = (longint'(64'd9876543210123)) + (longint'(64'd9876543210123));
  localparam PromotionTest_0011   = (longint'(64'd9876543210123)) + (shortint'(12345));
  localparam PromotionTest_0012   = (longint'(64'd9876543210123)) + (12345.0);
  localparam PromotionTest_0013   = (longint'(987654)) + (shortreal'(1.5));
  localparam PromotionTest_0014   = (longint'(64'd9876543210123)) + (1'sb1);
  localparam PromotionTest_0015   = (longint'(10)) + (integer'(1'sb1));
  localparam PromotionTest_0016   = (longint'(64'd9876543210123)) + (byte'(100));
  localparam PromotionTest_0017   = (shortint'(12345)) + (int'(123456789));
  localparam PromotionTest_0018   = (shortint'(12345)) + (longint'(64'd9876543210123));
  localparam PromotionTest_0019   = (shortint'(12345)) + (shortint'(12345));
  localparam PromotionTest_0020   = (shortint'(12345)) + (12345.0);
  localparam PromotionTest_0021   = (shortint'(1)) + (shortreal'(1.5));
  localparam PromotionTest_0022   = (shortint'(1)) + (1'sb1);
  localparam PromotionTest_0023   = (shortint'(1)) + (integer'(1'sb1));
  localparam PromotionTest_0024   = (shortint'(12345)) + (byte'(100));
  localparam PromotionTest_0025   = (1.5) + (int'(1));
  localparam PromotionTest_0026   = (1.5) + (longint'(1));
  localparam PromotionTest_0027   = (1.5) + (shortint'(1));
  localparam PromotionTest_0028   = (1.5) + (1.0);
  localparam PromotionTest_0029   = (1.5) + (shortreal'(1.0));
  localparam PromotionTest_0030   = (1.5) + (1'sb1);
  localparam PromotionTest_0031   = (1.5) + (integer'(1'sb1));
  localparam PromotionTest_0032   = (1.5) + (byte'(1));
  localparam PromotionTest_0033   = (shortreal'(1.5)) + (int'(1));
  localparam PromotionTest_0034   = (shortreal'(1.5)) + (longint'(1));
  localparam PromotionTest_0035   = (shortreal'(1.5)) + (shortint'(1));
  localparam PromotionTest_0036   = (shortreal'(1.5)) + (1.0);
  localparam PromotionTest_0037   = (shortreal'(1.5)) + (shortreal'(1.0));
  localparam PromotionTest_0038   = (shortreal'(1.5)) + (1'sb1);
  localparam PromotionTest_0039   = (shortreal'(1.5)) + (integer'(1'sb1));
  localparam PromotionTest_0040   = (shortreal'(1.5)) + (byte'(1));
  localparam PromotionTest_0041   = (1'sb1) + (int'(1));
  localparam PromotionTest_0042   = (1'sb1) + (longint'(1));
  localparam PromotionTest_0043   = (1'sb1) + (shortint'(1));
  localparam PromotionTest_0044   = (1'sb1) + (1.5);
  localparam PromotionTest_0045   = (1'sb1) + (shortreal'(1.5));
  localparam PromotionTest_0046   = (1'sb1) + (1'sb1);
  localparam PromotionTest_0047   = (1'sb1) + (integer'(1'sb1));
  localparam PromotionTest_0048   = (1'sb1) + (byte'(1));
  localparam PromotionTest_0049   = (integer'(1'sb1)) + (int'(1));
  localparam PromotionTest_0050   = (integer'(1'sb1)) + (longint'(1));
  localparam PromotionTest_0051   = (integer'(1'sb1)) + (shortint'(1));
  localparam PromotionTest_0052   = (integer'(1'sb1)) + (1.5);
  localparam PromotionTest_0053   = (integer'(1'sb1)) + (shortreal'(1.5));
  localparam PromotionTest_0054   = (integer'(1'sb1)) + (1'sb1);
  localparam PromotionTest_0055   = (integer'(1'sb1)) + (integer'(1'sb1));
  localparam PromotionTest_0056   = (integer'(1'sb1)) + (byte'(1));
  localparam PromotionTest_0057   = (byte'(100)) + (int'(123456789));
  localparam PromotionTest_0058   = (byte'(100)) + (longint'(64'd9876543210123));
  localparam PromotionTest_0059   = (byte'(100)) + (shortint'(12345));
  localparam PromotionTest_0060   = (byte'(1)) + (1.5);
  localparam PromotionTest_0061   = (byte'(1)) + (shortreal'(1.5));
  localparam PromotionTest_0062   = (byte'(1)) + (1'sb1);
  localparam PromotionTest_0063   = (byte'(1)) + (integer'(1'sb1));
  localparam PromotionTest_0064   = (byte'(1)) + (byte'(1));
  localparam BinaryTest_0001      = (int'(10)) + (int'(20));
  localparam BinaryTest_0002      = (unsigned'(int'(10))) + (unsigned'(int'(20)));
  localparam BinaryTest_0003      = (int'(10)) + (int'(20));
  localparam BinaryTest_0004      = (int'(-20)) + (int'(10));
  localparam BinaryTest_0005      = (int'(50)) + (int'(-25));
  localparam BinaryTest_0006      = (int'(-5)) + (int'(3));
  localparam BinaryTest_0007      = (longint'(2147483647)) + (longint'(1));
  localparam BinaryTest_0008      = (unsigned'(longint'(64'd4294967295))) + (unsigned'(longint'(1)));
  localparam BinaryTest_0009      = (shortint'(100)) + (shortint'(50));
  localparam BinaryTest_0010      = (byte'(4)) + (byte'(8));
  localparam BinaryTest_0012      = (3.14) + (2.0);
  localparam BinaryTest_0013      = (shortreal'((-1.5))) + (shortreal'(0.75));
  localparam BinaryTest_0014      = (integer'(8'sb01100100)) + (integer'(9'sb011001000));
  localparam BinaryTest_0015      = (time'(100)) + (time'(50));
  localparam BinaryTest_0016      = (int'(20)) - (int'(10));
  localparam BinaryTest_0017      = (unsigned'(int'(30))) - (unsigned'(int'(10)));
  localparam BinaryTest_0018      = (int'(-10)) - (int'(20));
  localparam BinaryTest_0019      = (int'(-50)) - (int'(-25));
  localparam BinaryTest_0020      = (int'(5)) - (int'(-3));
  localparam BinaryTest_0021      = (longint'(2147483647)) - (longint'(1));
  localparam BinaryTest_0022      = (unsigned'(longint'(64'd4294967295))) - (unsigned'(longint'(1)));
  localparam BinaryTest_0023      = (shortint'(100)) - (shortint'(50));
  localparam BinaryTest_0024      = (byte'(9)) - (byte'(4));
  localparam BinaryTest_0026      = (5.14) - (2.0);
  localparam BinaryTest_0027      = (shortreal'((-1.5))) - (shortreal'(0.75));
  localparam BinaryTest_0028      = (integer'(8'sb11001000)) - (integer'(8'sb01100100));
  localparam BinaryTest_0029      = (time'(1000)) - (time'(250));
  localparam BinaryTest_0030      = (int'(20)) / (int'(10));
  localparam BinaryTest_0031      = (unsigned'(int'(40))) / (unsigned'(int'(5)));
  localparam BinaryTest_0032      = (int'(-30)) / (int'(10));
  localparam BinaryTest_0033      = (int'(-50)) / (int'(-5));
  localparam BinaryTest_0034      = (longint'(2147483640)) / (longint'(10));
  localparam BinaryTest_0035      = (unsigned'(longint'(64'd4294967295))) / (unsigned'(longint'(3)));
  localparam BinaryTest_0036      = (shortint'(100)) / (shortint'(4));
  localparam BinaryTest_0037      = (byte'(9)) / (byte'(2));
  localparam BinaryTest_0039      = (10.0) / (4.0);
  localparam BinaryTest_0040      = (shortreal'((-3.0))) / (shortreal'(2.0));
  localparam BinaryTest_0041      = (integer'(8'sb11001000)) / (integer'(8'sb01100100));
  localparam BinaryTest_0042      = (time'(1000)) / (time'(50));
  localparam BinaryTest_0051      = (int'(5)) * (int'(4));
  localparam BinaryTest_0052      = (unsigned'(int'(7))) * (unsigned'(int'(3)));
  localparam BinaryTest_0053      = (int'(-6)) * (int'(10));
  localparam BinaryTest_0054      = (int'(-4)) * (int'(-8));
  localparam BinaryTest_0055      = (longint'(2000000)) * (longint'(3000));
  localparam BinaryTest_0056      = (integer'(4'sb0100)) * (integer'(4'sb0010));
  localparam BinaryTest_0057      = (shortint'(12)) * (shortint'(4));
  localparam BinaryTest_0058      = (byte'(9)) * (byte'(0));
  localparam BinaryTest_0060      = (3.0) * (2.5);
  localparam BinaryTest_0061      = (shortreal'((-1.5))) * (shortreal'(2.0));
  localparam BinaryTest_0062      = (time'(100)) * (time'(5));
  localparam BinaryTest_0063      = (int'(20)) % (int'(6));
  localparam BinaryTest_0064      = (unsigned'(int'(19))) % (unsigned'(int'(5)));
  localparam BinaryTest_0065      = (int'(-13)) % (int'(5));
  localparam BinaryTest_0066      = (int'(-13)) % (int'(-5));
  localparam BinaryTest_0067      = (longint'(64'd4294967295)) % (longint'(1000));
  // localparam BinaryTest_0069      = (10.5) % (3.0);  // not valid SystemVerilog: vpiModOp does not take a real operand (Table 11-1)
  localparam BinaryTest_0070      = (integer'(8'sb11001001)) % (integer'(4'sb1010));
  localparam BinaryTest_0071      = (time'(105)) % (time'(10));
  localparam BinaryTest_0075      = (int'(2)) ** (int'(8));
  localparam BinaryTest_0076      = (int'(-2)) ** (int'(3));
  localparam BinaryTest_0077      = (int'(5)) ** (int'(0));
  localparam BinaryTest_0078      = (longint'(10)) ** (longint'(6));
  localparam BinaryTest_0080      = (2.0) ** (4.0);
  localparam BinaryTest_0081      = (integer'(10'sb0000000011)) ** (integer'(10'sb0000000110));
  localparam BinaryTest_0082      = (time'(10)) ** (time'(2));
  // localparam BinaryTest_0083      = (shortreal'(1.5)) ** (shortreal'(0.0));  // disabled case
  localparam BinaryTest_0084      = (int'(10)) ** (int'(-1));
  localparam BinaryTest_0085      = (int'(5)) == (int'(5));
  localparam BinaryTest_0086      = (int'(5)) == (int'(6));
  localparam BinaryTest_0087      = (int'(-10)) == (int'(-10));
  localparam BinaryTest_0088      = (int'(-3)) == (int'(7));
  localparam BinaryTest_0089      = (integer'(10'sb0000000011)) == (integer'(10'sb0000000011));
  localparam BinaryTest_0091      = (2.5) == (2.5);
  localparam BinaryTest_0092      = (shortreal'(2.5)) == (shortreal'(3.5));
  localparam BinaryTest_0095      = (time'(100)) == (time'(100));
  localparam BinaryTest_0100      = (int'(5)) != (int'(6));
  localparam BinaryTest_0101      = (int'(5)) != (int'(5));
  localparam BinaryTest_0102      = (int'(-7)) != (int'(-8));
  localparam BinaryTest_0103      = (int'(-7)) != (int'(-7));
  localparam BinaryTest_0104      = (longint'(123456)) != (longint'(123455));
  localparam BinaryTest_0105      = (2.5) != (2.6);
  localparam BinaryTest_0107      = (time'(55)) != (time'(55));
  localparam BinaryTest_0112      = (int'(10)) > (int'(5));
  localparam BinaryTest_0113      = (int'(-5)) > (int'(-10));
  localparam BinaryTest_0114      = (unsigned'(int'(20))) > (unsigned'(int'(30)));
  localparam BinaryTest_0116      = (shortint'(120)) > (shortint'(100));
  localparam BinaryTest_0117      = (unsigned'(byte'(200))) > (unsigned'(byte'(100)));
  localparam BinaryTest_0118      = (shortreal'(3.14)) > (shortreal'(2.72));
  localparam BinaryTest_0119      = (int'(5)) < (int'(10));
  localparam BinaryTest_0120      = (int'(-20)) < (int'(-5));
  localparam BinaryTest_0121      = (longint'(1000)) < (longint'(5));
  localparam BinaryTest_0123      = (shortint'(-5)) < (shortint'(0));
  localparam BinaryTest_0124      = (unsigned'(byte'(5))) < (unsigned'(byte'(10)));
  localparam BinaryTest_0125      = (shortreal'((-1.0))) < (shortreal'(0.0));
  localparam BinaryTest_0126      = (int'(10)) >= (int'(10));
  localparam BinaryTest_0127      = (int'(-5)) >= (int'(-10));
  localparam BinaryTest_0128      = (integer'(900)) >= (integer'(1000));
  localparam BinaryTest_0130      = (shortint'(0)) <= (shortint'(0));
  localparam BinaryTest_0131      = (shortreal'(2.5)) <= (shortreal'(2.6));
  localparam BinaryTest_0132      = (int'(10)) <= (int'(10));
  localparam BinaryTest_0133      = (int'(-50)) <= (int'(-1));
  localparam BinaryTest_0134      = (longint'(800)) <= (longint'(400));
  localparam BinaryTest_0136      = (unsigned'(int'(1))) && (unsigned'(int'(1)));
  localparam BinaryTest_0137      = (unsigned'(int'(1))) && (unsigned'(int'(0)));
  localparam BinaryTest_0138      = (unsigned'(longint'(-5))) && (unsigned'(longint'(10)));
  localparam BinaryTest_0139      = (unsigned'(shortint'(0))) && (unsigned'(shortint'(-3)));
  localparam BinaryTest_0140      = (unsigned'(byte'(1))) && (unsigned'(byte'(255)));
  localparam BinaryTest_0141      = (unsigned'(integer'(4'b0000))) && (unsigned'(integer'(4'b1111)));
  localparam BinaryTest_0142      = (time'(10)) && (time'(5));
  localparam BinaryTest_0143      = (3.14) && (0.0);
  localparam BinaryTest_0144      = (shortreal'(1.1)) && (shortreal'((-4.2)));
  localparam BinaryTest_0149      = (unsigned'(int'(1))) || (unsigned'(int'(0)));
  localparam BinaryTest_0150      = (unsigned'(int'(0))) || (unsigned'(int'(0)));
  localparam BinaryTest_0151      = (unsigned'(longint'(0))) || (unsigned'(longint'(-10)));
  localparam BinaryTest_0152      = (unsigned'(shortint'(0))) || (unsigned'(shortint'(99)));
  localparam BinaryTest_0153      = (unsigned'(byte'(255))) || (unsigned'(byte'(0)));
  localparam BinaryTest_0154      = (unsigned'(integer'(1'b0))) || (unsigned'(integer'(1'b0)));
  localparam BinaryTest_0155      = (time'(0)) || (time'(10));
  localparam BinaryTest_0156      = (0.0) || (1.2);
  localparam BinaryTest_0157      = (shortreal'(0.0)) || (shortreal'(0.0));
  localparam BinaryTest_0162      = (unsigned'(int'(5))) & (unsigned'(int'(3)));
  localparam BinaryTest_0163      = (unsigned'(longint'(15))) & (unsigned'(longint'(7)));
  localparam BinaryTest_0164      = (unsigned'(shortint'(2))) & (unsigned'(shortint'(1)));
  localparam BinaryTest_0165      = (unsigned'(byte'(255))) & (unsigned'(byte'(1)));
  localparam BinaryTest_0166      = (unsigned'(integer'(4'b1000))) & (unsigned'(integer'(4'b0100)));
  localparam BinaryTest_0167      = (time'(10)) & (time'(3));
  localparam BinaryTest_0174      = (unsigned'(int'(5))) | (unsigned'(int'(3)));
  localparam BinaryTest_0175      = (unsigned'(longint'(8))) | (unsigned'(longint'(1)));
  localparam BinaryTest_0176      = (unsigned'(shortint'(2))) | (unsigned'(shortint'(1)));
  localparam BinaryTest_0177      = (unsigned'(byte'(128))) | (unsigned'(byte'(1)));
  localparam BinaryTest_0178      = (unsigned'(integer'(4'b0100))) | (unsigned'(integer'(4'b0010)));
  localparam BinaryTest_0179      = (time'(10)) | (time'(3));
  localparam BinaryTest_0185      = (unsigned'(int'(5))) ^ (unsigned'(int'(3)));
  localparam BinaryTest_0186      = (unsigned'(longint'(12))) ^ (unsigned'(longint'(10)));
  localparam BinaryTest_0187      = (unsigned'(shortint'(7))) ^ (unsigned'(shortint'(3)));
  localparam BinaryTest_0188      = (unsigned'(byte'(255))) ^ (unsigned'(byte'(1)));
  localparam BinaryTest_0189      = (unsigned'(integer'(4'b1000))) ^ (unsigned'(integer'(4'b0100)));
  localparam BinaryTest_0194      = (unsigned'(int'(5))) ~^ (unsigned'(int'(3)));
  localparam BinaryTest_0195      = (unsigned'(longint'(12))) ~^ (unsigned'(longint'(10)));
  localparam BinaryTest_0196      = (unsigned'(shortint'(7))) ~^ (unsigned'(shortint'(3)));
  localparam BinaryTest_0197      = (unsigned'(byte'(255))) ~^ (unsigned'(byte'(1)));
  localparam BinaryTest_0198      = (unsigned'(integer'(4'b1000))) ~^ (unsigned'(integer'(4'b0100)));
  localparam BinaryTest_0204      = (unsigned'(int'(-1))) && (unsigned'(int'(-5)));
  localparam BinaryTest_0205      = (unsigned'(integer'(8'b11111001))) && (unsigned'(integer'(1'b0)));
  localparam BinaryTest_0206      = (unsigned'(longint'(-3))) || (unsigned'(longint'(-8)));
  localparam BinaryTest_0207      = (unsigned'(int'(-1))) || (unsigned'(int'(0)));
  localparam BinaryTest_0208      = (unsigned'(int'(-5))) & (unsigned'(int'(-3)));
  localparam BinaryTest_0212      = (unsigned'(longint'(-6))) ^ (unsigned'(longint'(-3)));
  localparam BinaryTest_0213      = (unsigned'(shortint'(-1))) ^ (unsigned'(shortint'(-1)));
  localparam BinaryTest_0214      = (unsigned'(int'(-5))) ~^ (unsigned'(int'(-5)));
  localparam BinaryTest_0210      = (unsigned'(integer'(32'b11111111111111111111111111111100))) | (unsigned'(integer'(32'b11111111111111111111111111111110)));
  localparam BinaryTest_0215      = (unsigned'(integer'(32'b11111111111111111111111111111110))) ~^ (unsigned'(integer'(32'b11111111111111111111111111111101)));
  localparam BinaryTest_0216      = (unsigned'(int'(0))) << (unsigned'(int'(4)));
  localparam BinaryTest_0217      = (unsigned'(int'(1))) << (unsigned'(int'(0)));
  localparam BinaryTest_0218      = (unsigned'(int'(-1))) << (unsigned'(int'(1)));
  localparam BinaryTest_0219      = (unsigned'(int'(8))) << (unsigned'(int'(32)));
  localparam BinaryTest_0220      = (int'(-16)) >> (int'(2));
  localparam BinaryTest_0221      = (unsigned'(int'(256))) >> (unsigned'(int'(8)));
  localparam BinaryTest_0222      = (int'(-2)) <<< (int'(3));
  localparam BinaryTest_0223      = (int'(-128)) >>> (int'(7));
  localparam BinaryTest_0224      = (unsigned'(int'(64'd2147483648))) << (unsigned'(int'(1)));
  localparam BinaryTest_0226      = (unsigned'(int'(5))) >> (unsigned'(int'(-1)));
  localparam BinaryTest_0227      = (4'b1x01) << (4'b0010);
  localparam BinaryTest_0228      = (4'b1x01) >> (4'b0010);
  localparam BinaryTest_0228_2    = (unsigned'(int'(2147483647))) << (unsigned'(int'(1)));
  localparam BinaryTest_0229      = (int'(-64'd2147483648)) >> (int'(31));
  localparam BinaryTest_0230      = (unsigned'(int'(1))) << (unsigned'(int'(0)));
  localparam BinaryTest_0231      = (unsigned'(integer'(1'b0))) << (unsigned'(integer'(3'b101)));
  localparam BinaryTest_0232      = (unsigned'(integer'(1'b1))) << (unsigned'(integer'(1'b1)));
  localparam BinaryTest_0233      = (integer'(32'sb11111111111111111111111111111111)) << (integer'(2'sb11));
  localparam BinaryTest_0234      = (integer'(32'sb11111111111111111100000000000000)) >> (integer'(4'sb1010));
  localparam BinaryTest_0235      = (unsigned'(integer'(11'b10000000000))) >> (unsigned'(integer'(4'b1010)));
  localparam BinaryTest_0236      = (integer'(32'sb11111111111111111111111111111110)) <<< (integer'(3'sb100));
  localparam BinaryTest_0237      = (integer'(32'sb11111111111111111000000000000000)) >>> (integer'(5'sb10000));
  localparam BinaryTest_0238      = (unsigned'(integer'(1'b1))) << (unsigned'(integer'(6'b111111)));
  localparam BinaryTest_0239      = (unsigned'(integer'(64'b1000000000000000000000000000000000000000000000000000000000000000))) >> (unsigned'(integer'(6'b111111)));
  localparam BinaryTest_0240      = (unsigned'(integer'(8'b11111111))) << (unsigned'(integer'(4'b1000)));
  localparam BinaryTest_0243      = (integer'(32'sb10000000000000000000000000000000)) >>> (integer'(1'sb1));
  localparam BinaryTest_0244      = (unsigned'(integer'(1'b0))) << (unsigned'(integer'(1'b0)));
  localparam BinaryTest_0281      = (unsigned'(integer'(8'b1x010010))) << (unsigned'(integer'(2'b11)));
  localparam BinaryTest_0245      = (unsigned'(longint'(1))) << (unsigned'(longint'(1)));
  localparam BinaryTest_0245_2    = (unsigned'(longint'(1))) << (unsigned'(longint'(1)));
  localparam BinaryTest_0246      = (longint'(-1)) << (longint'(2));
  localparam BinaryTest_0247      = (unsigned'(longint'(1))) << (unsigned'(longint'(63)));
  localparam BinaryTest_0248      = (longint'(-64'd9223372036854775808)) >> (longint'(63));
  localparam BinaryTest_0249      = (unsigned'(longint'(1024))) >> (unsigned'(longint'(10)));
  localparam BinaryTest_0250      = (longint'(-2)) <<< (longint'(4));
  localparam BinaryTest_0251      = (longint'(-128)) >>> (longint'(7));
  localparam BinaryTest_0253      = (unsigned'(longint'(255))) << (unsigned'(longint'(8)));
  localparam BinaryTest_0256      = (unsigned'(longint'(0))) << (unsigned'(longint'(0)));
  localparam BinaryTest_0257      = (unsigned'(longint'(2))) >> (unsigned'(longint'(1)));
  localparam BinaryTest_0258      = (shortint'(-1)) << (shortint'(1));
  localparam BinaryTest_0259      = (shortint'(15)) << (shortint'(1));
  localparam BinaryTest_0260      = (shortint'(-32768)) >> (shortint'(1));
  localparam BinaryTest_0261      = (unsigned'(shortint'(255))) >> (unsigned'(shortint'(4)));
  localparam BinaryTest_0262      = (shortint'(-2)) <<< (shortint'(8));
  localparam BinaryTest_0263      = (shortint'(-1024)) >>> (shortint'(6));
  localparam BinaryTest_0264      = (unsigned'(shortint'(4'b1010))) << (unsigned'(shortint'(2)));
  localparam BinaryTest_0265      = (unsigned'(shortint'(15))) << (unsigned'(shortint'(4)));
  localparam BinaryTest_0267      = (unsigned'(shortint'(0))) << (unsigned'(shortint'(31)));
  localparam BinaryTest_0268      = (shortint'(-1)) >>> (shortint'(15));
  localparam BinaryTest_0269      = (unsigned'(shortint'(255))) >> (unsigned'(shortint'(4)));
  localparam BinaryTest_0271      = (unsigned'(shortint'(2))) <<< (unsigned'(shortint'(3)));
  localparam BinaryTest_0272      = (shortint'(-16)) >> (shortint'(2));
  localparam BinaryTest_0273      = (unsigned'(byte'(1))) << (unsigned'(byte'(1)));
  localparam BinaryTest_0274      = (unsigned'(byte'(255))) << (unsigned'(byte'(1)));
  localparam BinaryTest_0275      = (unsigned'(byte'(128))) >> (unsigned'(byte'(7)));
  localparam BinaryTest_0276      = (byte'(-128)) >>> (byte'(7));
  localparam BinaryTest_0277      = (unsigned'(byte'(2))) <<< (unsigned'(byte'(4)));
  localparam BinaryTest_0278      = (unsigned'(byte'(0))) << (unsigned'(byte'(8)));
  localparam BinaryTest_0280      = (unsigned'(byte'(15))) << (unsigned'(byte'(4)));
  localparam BinaryTest_0282      = (byte'(-2)) >> (byte'(1));
  localparam BinaryTest_0283      = (byte'(-1)) >>> (byte'(8));
  localparam BinaryTest_0284      = (unsigned'(byte'(4))) <<< (unsigned'(byte'(2)));
  localparam BinaryTest_0285      = (unsigned'(byte'(1))) << (unsigned'(byte'(31)));
  localparam BinaryTest_0286      = (unsigned'(byte'(0))) >> (unsigned'(byte'(0)));
  localparam BinaryTest_0011      = (9'sb011111111) + (9'sb000000001);
  localparam BinaryTest_0025      = (9'sb100000000) - (9'sb000000001);
  localparam BinaryTest_0038      = (5'sb10000) / (5'sb00010);
  localparam BinaryTest_0059      = (4'sb0011) * (4'sb0100);
  localparam BinaryTest_0068      = (8'sb11111111) % (8'sb00001010);
  localparam BinaryTest_0079      = (5'sb00010) ** (5'sb00100);
  localparam BinaryTest_0093      = (8'sb10101010) == (8'sb10101010);
  localparam BinaryTest_0094      = (8'sb10101010) == (8'sb10101011);
  localparam BinaryTest_0096      = (4'sb10X1) == (4'sb10X1);
  localparam BinaryTest_0097      = (4'sb10Z1) == (4'sb10Z1);
  localparam BinaryTest_0098      = (4'sb10X1) == (4'sb1001);
  localparam BinaryTest_0099      = (4'sb10Z1) == (4'sb1001);
  localparam BinaryTest_0106      = (8'sb11111111) != (8'sb11111110);
  localparam BinaryTest_0108      = (4'sb10X1) != (4'sb10X1);
  localparam BinaryTest_0109      = (4'sb10Z1) != (4'sb10Z1);
  localparam BinaryTest_0110      = (4'sb10X1) != (4'sb1001);
  localparam BinaryTest_0111      = (4'sb10Z1) != (4'sb1001);
  localparam BinaryTest_0115      = (8'sb11111111) > (8'sb11111110);
  localparam BinaryTest_0122      = (4'sb0001) < (4'sb1111);
  localparam BinaryTest_0129      = (8'sb11111111) >= (8'sb11111111);
  localparam BinaryTest_0135      = (4'sb1111) <= (4'sb1111);
  localparam BinaryTest_0145      = (4'b1111) && (4'b0001);
  localparam BinaryTest_0146      = (4'b0000) && (4'b0100);
  localparam BinaryTest_0158      = (4'b0000) || (4'b0100);
  localparam BinaryTest_0159      = (4'b0000) || (4'b0000);
  localparam BinaryTest_0168      = (4'b1010) & (4'b1100);
  localparam BinaryTest_0169      = (4'b1x0z) & (4'b1111);
  localparam BinaryTest_0180      = (4'b1010) | (4'b0101);
  localparam BinaryTest_0180_2    = (4'b1010) ^ (4'b1100);
  localparam BinaryTest_0191      = (4'b10xz) ^ (4'b0101);
  localparam BinaryTest_0199      = (4'b1010) ~^ (4'b1100);
  localparam BinaryTest_0200      = (4'b10xz) ~^ (4'b0101);
  localparam BinaryTest_0330      = (4'b0001) << (4'b0001);
  localparam BinaryTest_0331      = (4'b1x01) << (4'b0010);
  localparam BinaryTest_0332      = (8'b11110000) >> (8'b00000100);
  localparam BinaryTest_0333      = (8'b10000000) >>> (8'b00000001);
  localparam BinaryTest_0334      = (8'b11111111) << (8'b00001000);
  localparam BinaryTest_0335      = (4'b1010) >> (4'b0010);
  localparam BinaryTest_0336      = (1'bx) << (1'b1);
  localparam BinaryTest_0337      = (8'b01100001) <<< (8'b00000011);
  localparam BinaryTest_0338      = (8'sb11100000) >>> (8'sb00000011);
  localparam BinaryTest_0339      = (4'b0001) >> (4'b0001);
  localparam BinaryTest_0340      = (8'b11111111) << (8'b00001000);
  localparam BinaryTest_0341      = (8'b00000001) >> (8'b00001000);
  localparam BinaryTest_0342      = (32'b10000000000000000000000000000000) << (32'b00000000000000000000000000000001);
  localparam BinaryTest_0343      = (32'b10000000000000000000000000000000) >> (32'b00000000000000000000000000011111);
  // localparam BinaryTest_0371      = (int'(6)) vpiUnaryNandOp (int'(3));  // not valid SystemVerilog: vpiUnaryNandOp is not a binary expression operator
  // localparam BinaryTest_0372      = (int'(6)) vpiUnaryNorOp (int'(3));  // not valid SystemVerilog: vpiUnaryNorOp is not a binary expression operator
  localparam BinaryTest_0373      = (byte'(4)) + (byte'(4));
  localparam BinaryTest_0374      = (shortint'(4)) + (shortint'(4));
  localparam BinaryTest_0375      = (longint'(4)) + (longint'(4));
  localparam BinaryTest_0375_2    = (unsigned'(int'(1))) -> (unsigned'(int'(0)));
  // localparam BinaryTest_0376      = (unsigned'(int'(1))) vpiNonOverlapImplyOp (unsigned'(int'(1)));  // not valid SystemVerilog: vpiNonOverlapImplyOp is not a binary expression operator
  // localparam BinaryTest_0377      = (unsigned'(int'(1))) vpiOverlapImplyOp (unsigned'(int'(1)));  // not valid SystemVerilog: vpiOverlapImplyOp is not a binary expression operator
  localparam BinaryTest_0378      = (1'b0) & (1'b0);
  localparam BinaryTest_0379      = (1'b0) & (1'b1);
  localparam BinaryTest_0380      = (1'b0) & (1'bx);
  localparam BinaryTest_0381      = (1'b0) & (1'bz);
  localparam BinaryTest_0382      = (1'b1) & (1'b0);
  localparam BinaryTest_0383      = (1'b1) & (1'b1);
  localparam BinaryTest_0384      = (1'b1) & (1'bx);
  localparam BinaryTest_0385      = (1'b1) & (1'bz);
  localparam BinaryTest_0386      = (1'bx) & (1'b0);
  localparam BinaryTest_0387      = (1'bx) & (1'b1);
  localparam BinaryTest_0388      = (1'bx) & (1'bx);
  localparam BinaryTest_0389      = (1'bx) & (1'bz);
  localparam BinaryTest_0390      = (1'bz) & (1'b0);
  localparam BinaryTest_0391      = (1'bz) & (1'b1);
  localparam BinaryTest_0392      = (1'bz) & (1'bx);
  localparam BinaryTest_0393      = (1'bz) & (1'bz);
  localparam BinaryTest_0394      = (1'b0) | (1'b0);
  localparam BinaryTest_0395      = (1'b0) | (1'b1);
  localparam BinaryTest_0396      = (1'b0) | (1'bx);
  localparam BinaryTest_0397      = (1'b0) | (1'bz);
  localparam BinaryTest_0398      = (1'b1) | (1'b0);
  localparam BinaryTest_0399      = (1'b1) | (1'b1);
  localparam BinaryTest_0400      = (1'b1) | (1'bx);
  localparam BinaryTest_0401      = (1'b1) | (1'bz);
  localparam BinaryTest_0402      = (1'bx) | (1'b0);
  localparam BinaryTest_0403      = (1'bx) | (1'b1);
  localparam BinaryTest_0404      = (1'bx) | (1'bx);
  localparam BinaryTest_0405      = (1'bx) | (1'bz);
  localparam BinaryTest_0406      = (1'bz) | (1'b0);
  localparam BinaryTest_0407      = (1'bz) | (1'b1);
  localparam BinaryTest_0408      = (1'bz) | (1'bx);
  localparam BinaryTest_0409      = (1'bz) | (1'bz);
  localparam BinaryTest_0394_2    = (1'b0) | (1'b0);
  localparam BinaryTest_0395_2    = (1'b0) | (1'b1);
  localparam BinaryTest_0396_2    = (1'b0) | (1'bx);
  localparam BinaryTest_0397_2    = (1'b0) | (1'bz);
  localparam BinaryTest_0398_2    = (1'b1) | (1'b0);
  localparam BinaryTest_0399_2    = (1'b1) | (1'b1);
  localparam BinaryTest_0400_2    = (1'b1) | (1'bx);
  localparam BinaryTest_0401_2    = (1'b1) | (1'bz);
  localparam BinaryTest_0402_2    = (1'bx) | (1'b0);
  localparam BinaryTest_0403_2    = (1'bx) | (1'b1);
  localparam BinaryTest_0404_2    = (1'bx) | (1'bx);
  localparam BinaryTest_0405_2    = (1'bx) | (1'bz);
  localparam BinaryTest_0406_2    = (1'bz) | (1'b0);
  localparam BinaryTest_0407_2    = (1'bz) | (1'b1);
  localparam BinaryTest_0408_2    = (1'bz) | (1'bx);
  localparam BinaryTest_0409_2    = (1'bz) | (1'bz);
  localparam BinaryTest_0410      = (1'b0) ^ (1'b0);
  localparam BinaryTest_0411      = (1'b0) ^ (1'b1);
  localparam BinaryTest_0412      = (1'b0) ^ (1'bx);
  localparam BinaryTest_0413      = (1'b0) ^ (1'bz);
  localparam BinaryTest_0414      = (1'b1) ^ (1'b0);
  localparam BinaryTest_0415      = (1'b1) ^ (1'b1);
  localparam BinaryTest_0416      = (1'b1) ^ (1'bx);
  localparam BinaryTest_0417      = (1'b1) ^ (1'bz);
  localparam BinaryTest_0418      = (1'bx) ^ (1'b0);
  localparam BinaryTest_0419      = (1'bx) ^ (1'b1);
  localparam BinaryTest_0420      = (1'bx) ^ (1'bx);
  localparam BinaryTest_0421      = (1'bx) ^ (1'bz);
  localparam BinaryTest_0422      = (1'bz) ^ (1'b0);
  localparam BinaryTest_0423      = (1'bz) ^ (1'b1);
  localparam BinaryTest_0424      = (1'bz) ^ (1'bx);
  localparam BinaryTest_0425      = (1'bz) ^ (1'bz);
  localparam BinaryTest_0426      = (1'b0) ~^ (1'b0);
  localparam BinaryTest_0427      = (1'b0) ~^ (1'b1);
  localparam BinaryTest_0428      = (1'b0) ~^ (1'bx);
  localparam BinaryTest_0429      = (1'b0) ~^ (1'bz);
  localparam BinaryTest_0430      = (1'b1) ~^ (1'b0);
  localparam BinaryTest_0431      = (1'b1) ~^ (1'b1);
  localparam BinaryTest_0432      = (1'b1) ~^ (1'bx);
  localparam BinaryTest_0433      = (1'b1) ~^ (1'bz);
  localparam BinaryTest_0434      = (1'bx) ~^ (1'b0);
  localparam BinaryTest_0435      = (1'bx) ~^ (1'b1);
  localparam BinaryTest_0436      = (1'bx) ~^ (1'bx);
  localparam BinaryTest_0437      = (1'bx) ~^ (1'bz);
  localparam BinaryTest_0438      = (1'bz) ~^ (1'b0);
  localparam BinaryTest_0439      = (1'bz) ~^ (1'b1);
  localparam BinaryTest_0440      = (1'bz) ~^ (1'bx);
  localparam BinaryTest_0441      = (1'bz) ~^ (1'bz);
  localparam BinaryTest_0442      = (1'b0) <= (1'b0);
  localparam BinaryTest_0443      = (1'b0) <= (1'b1);
  localparam BinaryTest_0444      = (1'b0) <= (1'bx);
  localparam BinaryTest_0445      = (1'b0) <= (1'bz);
  localparam BinaryTest_0446      = (1'b1) <= (1'b0);
  localparam BinaryTest_0447      = (1'b1) <= (1'b1);
  localparam BinaryTest_0448      = (1'b1) <= (1'bx);
  localparam BinaryTest_0449      = (1'b1) <= (1'bz);
  localparam BinaryTest_0450      = (1'bx) <= (1'b0);
  localparam BinaryTest_0451      = (1'bx) <= (1'b1);
  localparam BinaryTest_0452      = (1'bx) <= (1'bx);
  localparam BinaryTest_0453      = (1'bx) <= (1'bz);
  localparam BinaryTest_0454      = (1'bz) <= (1'b0);
  localparam BinaryTest_0455      = (1'bz) <= (1'b1);
  localparam BinaryTest_0456      = (1'bz) <= (1'bx);
  localparam BinaryTest_0457      = (1'bz) <= (1'bz);
  localparam BinaryTest_0458      = (1'b0) >= (1'b0);
  localparam BinaryTest_0459      = (1'b0) >= (1'b1);
  localparam BinaryTest_0460      = (1'b0) >= (1'bx);
  localparam BinaryTest_0461      = (1'b0) >= (1'bz);
  localparam BinaryTest_0462      = (1'b1) >= (1'b0);
  localparam BinaryTest_0463      = (1'b1) >= (1'b1);
  localparam BinaryTest_0464      = (1'b1) >= (1'bx);
  localparam BinaryTest_0465      = (1'b1) >= (1'bz);
  localparam BinaryTest_0466      = (1'bx) >= (1'b0);
  localparam BinaryTest_0467      = (1'bx) >= (1'b1);
  localparam BinaryTest_0468      = (1'bx) >= (1'bx);
  localparam BinaryTest_0469      = (1'bx) >= (1'bz);
  localparam BinaryTest_0470      = (1'bz) >= (1'b0);
  localparam BinaryTest_0471      = (1'bz) >= (1'b1);
  localparam BinaryTest_0472      = (1'bz) >= (1'bx);
  localparam BinaryTest_0473      = (1'bz) >= (1'bz);
  localparam BinaryTest_0474      = (1'b0) < (1'b0);
  localparam BinaryTest_0475      = (1'b0) < (1'b1);
  localparam BinaryTest_0476      = (1'b0) < (1'bx);
  localparam BinaryTest_0477      = (1'b0) < (1'bz);
  localparam BinaryTest_0478      = (1'b1) < (1'b0);
  localparam BinaryTest_0479      = (1'b1) < (1'b1);
  localparam BinaryTest_0480      = (1'b1) < (1'bx);
  localparam BinaryTest_0481      = (1'b1) < (1'bz);
  localparam BinaryTest_0482      = (1'bx) < (1'b0);
  localparam BinaryTest_0483      = (1'bx) < (1'b1);
  localparam BinaryTest_0484      = (1'bx) < (1'bx);
  localparam BinaryTest_0485      = (1'bx) < (1'bz);
  localparam BinaryTest_0486      = (1'bz) < (1'b0);
  localparam BinaryTest_0487      = (1'bz) < (1'b1);
  localparam BinaryTest_0488      = (1'bz) < (1'bx);
  localparam BinaryTest_0489      = (1'bz) < (1'bz);
  localparam BinaryTest_0490      = (1'b0) > (1'b0);
  localparam BinaryTest_0491      = (1'b0) > (1'b1);
  localparam BinaryTest_0492      = (1'b0) > (1'bx);
  localparam BinaryTest_0493      = (1'b0) > (1'bz);
  localparam BinaryTest_0494      = (1'b1) > (1'b0);
  localparam BinaryTest_0495      = (1'b1) > (1'b1);
  localparam BinaryTest_0496      = (1'b1) > (1'bx);
  localparam BinaryTest_0497      = (1'b1) > (1'bz);
  localparam BinaryTest_0498      = (1'bx) > (1'b0);
  localparam BinaryTest_0499      = (1'bx) > (1'b1);
  localparam BinaryTest_0500      = (1'bx) > (1'bx);
  localparam BinaryTest_0501      = (1'bx) > (1'bz);
  localparam BinaryTest_0502      = (1'bz) > (1'b0);
  localparam BinaryTest_0503      = (1'bz) > (1'b1);
  localparam BinaryTest_0504      = (1'bz) > (1'bx);
  localparam BinaryTest_0505      = (1'bz) > (1'bz);
  localparam BinaryTest_0506      = (1'b0) == (1'b0);
  localparam BinaryTest_0507      = (1'b0) == (1'b1);
  localparam BinaryTest_0508      = (1'b0) == (1'bx);
  localparam BinaryTest_0509      = (1'b0) == (1'bz);
  localparam BinaryTest_0510      = (1'b1) == (1'b0);
  localparam BinaryTest_0511      = (1'b1) == (1'b1);
  localparam BinaryTest_0512      = (1'b1) == (1'bx);
  localparam BinaryTest_0513      = (1'b1) == (1'bz);
  localparam BinaryTest_0514      = (1'bx) == (1'b0);
  localparam BinaryTest_0515      = (1'bx) == (1'b1);
  localparam BinaryTest_0516      = (1'bx) == (1'bx);
  localparam BinaryTest_0517      = (1'bx) == (1'bz);
  localparam BinaryTest_0518      = (1'bz) == (1'b0);
  localparam BinaryTest_0519      = (1'bz) == (1'b1);
  localparam BinaryTest_0520      = (1'bz) == (1'bx);
  localparam BinaryTest_0521      = (1'bz) == (1'bz);
  localparam BinaryTest_0522      = (1'b0) === (1'b0);
  localparam BinaryTest_0523      = (1'b0) === (1'b1);
  localparam BinaryTest_0524      = (1'b0) === (1'bx);
  localparam BinaryTest_0525      = (1'b0) === (1'bz);
  localparam BinaryTest_0526      = (1'b1) === (1'b0);
  localparam BinaryTest_0527      = (1'b1) === (1'b1);
  localparam BinaryTest_0528      = (1'b1) === (1'bx);
  localparam BinaryTest_0529      = (1'b1) === (1'bz);
  localparam BinaryTest_0530      = (1'bx) === (1'b0);
  localparam BinaryTest_0531      = (1'bx) === (1'b1);
  localparam BinaryTest_0532      = (1'bx) === (1'bx);
  localparam BinaryTest_0533      = (1'bx) === (1'bz);
  localparam BinaryTest_0534      = (1'bz) === (1'b0);
  localparam BinaryTest_0535      = (1'bz) === (1'b1);
  localparam BinaryTest_0536      = (1'bz) === (1'bx);
  localparam BinaryTest_0537      = (1'bz) === (1'bz);
  localparam BinaryTest_0538      = (1'b0) != (1'b0);
  localparam BinaryTest_0539      = (1'b0) != (1'b1);
  localparam BinaryTest_0540      = (1'b0) != (1'bx);
  localparam BinaryTest_0541      = (1'b0) != (1'bz);
  localparam BinaryTest_0542      = (1'b1) != (1'b0);
  localparam BinaryTest_0543      = (1'b1) != (1'b1);
  localparam BinaryTest_0544      = (1'b1) != (1'bx);
  localparam BinaryTest_0545      = (1'b1) != (1'bz);
  localparam BinaryTest_0546      = (1'bx) != (1'b0);
  localparam BinaryTest_0547      = (1'bx) != (1'b1);
  localparam BinaryTest_0548      = (1'bx) != (1'bx);
  localparam BinaryTest_0549      = (1'bx) != (1'bz);
  localparam BinaryTest_0550      = (1'bz) != (1'b0);
  localparam BinaryTest_0551      = (1'bz) != (1'b1);
  localparam BinaryTest_0552      = (1'bz) != (1'bx);
  localparam BinaryTest_0553      = (1'bz) != (1'bz);
  localparam BinaryTest_0554      = (1'b0) !== (1'b0);
  localparam BinaryTest_0555      = (1'b0) !== (1'b1);
  localparam BinaryTest_0556      = (1'b0) !== (1'bx);
  localparam BinaryTest_0557      = (1'b0) !== (1'bz);
  localparam BinaryTest_0558      = (1'b1) !== (1'b0);
  localparam BinaryTest_0559      = (1'b1) !== (1'b1);
  localparam BinaryTest_0560      = (1'b1) !== (1'bx);
  localparam BinaryTest_0561      = (1'b1) !== (1'bz);
  localparam BinaryTest_0562      = (1'bx) !== (1'b0);
  localparam BinaryTest_0563      = (1'bx) !== (1'b1);
  localparam BinaryTest_0564      = (1'bx) !== (1'bx);
  localparam BinaryTest_0565      = (1'bx) !== (1'bz);
  localparam BinaryTest_0566      = (1'bz) !== (1'b0);
  localparam BinaryTest_0567      = (1'bz) !== (1'b1);
  localparam BinaryTest_0568      = (1'bz) !== (1'bx);
  localparam BinaryTest_0569      = (1'bz) !== (1'bz);
  localparam BinaryTest_0570      = (1'b0) + (1'b0);
  localparam BinaryTest_0571      = (1'b0) + (1'b1);
  localparam BinaryTest_0572      = (1'b0) + (1'bx);
  localparam BinaryTest_0573      = (1'b0) + (1'bz);
  localparam BinaryTest_0574      = (1'b1) + (1'b0);
  localparam BinaryTest_0575      = (1'b1) + (1'b1);
  localparam BinaryTest_0576      = (1'b1) + (1'bx);
  localparam BinaryTest_0577      = (1'b1) + (1'bz);
  localparam BinaryTest_0578      = (1'bx) + (1'b0);
  localparam BinaryTest_0579      = (1'bx) + (1'b1);
  localparam BinaryTest_0580      = (1'bx) + (1'bx);
  localparam BinaryTest_0581      = (1'bx) + (1'bz);
  localparam BinaryTest_0582      = (1'bz) + (1'b0);
  localparam BinaryTest_0583      = (1'bz) + (1'b1);
  localparam BinaryTest_0584      = (1'bz) + (1'bx);
  localparam BinaryTest_0585      = (1'bz) + (1'bz);
  localparam BinaryTest_0586      = (1'b0) - (1'b0);
  localparam BinaryTest_0587      = (1'b0) - (1'b1);
  localparam BinaryTest_0588      = (1'b0) - (1'bx);
  localparam BinaryTest_0589      = (1'b0) - (1'bz);
  localparam BinaryTest_0590      = (1'b1) - (1'b0);
  localparam BinaryTest_0591      = (1'b1) - (1'b1);
  localparam BinaryTest_0592      = (1'b1) - (1'bx);
  localparam BinaryTest_0593      = (1'b1) - (1'bz);
  localparam BinaryTest_0594      = (1'bx) - (1'b0);
  localparam BinaryTest_0595      = (1'bx) - (1'b1);
  localparam BinaryTest_0596      = (1'bx) - (1'bx);
  localparam BinaryTest_0597      = (1'bx) - (1'bz);
  localparam BinaryTest_0598      = (1'bz) - (1'b0);
  localparam BinaryTest_0599      = (1'bz) - (1'b1);
  localparam BinaryTest_0600      = (1'bz) - (1'bx);
  localparam BinaryTest_0601      = (1'bz) - (1'bz);
  localparam BinaryTest_0602      = (1'b0) * (1'b0);
  localparam BinaryTest_0603      = (1'b0) * (1'b1);
  localparam BinaryTest_0604      = (1'b0) * (1'bx);
  localparam BinaryTest_0605      = (1'b0) * (1'bz);
  localparam BinaryTest_0606      = (1'b1) * (1'b0);
  localparam BinaryTest_0607      = (1'b1) * (1'b1);
  localparam BinaryTest_0608      = (1'b1) * (1'bx);
  localparam BinaryTest_0609      = (1'b1) * (1'bz);
  localparam BinaryTest_0610      = (1'bx) * (1'b0);
  localparam BinaryTest_0611      = (1'bx) * (1'b1);
  localparam BinaryTest_0612      = (1'bx) * (1'bx);
  localparam BinaryTest_0613      = (1'bx) * (1'bz);
  localparam BinaryTest_0614      = (1'bz) * (1'b0);
  localparam BinaryTest_0615      = (1'bz) * (1'b1);
  localparam BinaryTest_0616      = (1'bz) * (1'bx);
  localparam BinaryTest_0617      = (1'bz) * (1'bz);
  localparam BinaryTest_0618      = (1'b0) * (1'b0);
  localparam BinaryTest_0619      = (1'b0) * (1'b1);
  localparam BinaryTest_0620      = (1'b0) * (1'bx);
  localparam BinaryTest_0621      = (1'b0) * (1'bz);
  localparam BinaryTest_0622      = (1'b1) * (1'b0);
  localparam BinaryTest_0623      = (1'b1) * (1'b1);
  localparam BinaryTest_0624      = (1'b1) * (1'bx);
  localparam BinaryTest_0625      = (1'b1) * (1'bz);
  localparam BinaryTest_0626      = (1'bx) * (1'b0);
  localparam BinaryTest_0627      = (1'bx) * (1'b1);
  localparam BinaryTest_0628      = (1'bx) * (1'bx);
  localparam BinaryTest_0629      = (1'bx) * (1'bz);
  localparam BinaryTest_0630      = (1'bz) * (1'b0);
  localparam BinaryTest_0631      = (1'bz) * (1'b1);
  localparam BinaryTest_0632      = (1'bz) * (1'bx);
  localparam BinaryTest_0633      = (1'bz) * (1'bz);
  localparam BinaryTest_0634      = (1'b0) && (1'b0);
  localparam BinaryTest_0635      = (1'b0) && (1'b1);
  localparam BinaryTest_0636      = (1'b0) && (1'bx);
  localparam BinaryTest_0637      = (1'b0) && (1'bz);
  localparam BinaryTest_0638      = (1'b1) && (1'b0);
  localparam BinaryTest_0639      = (1'b1) && (1'b1);
  localparam BinaryTest_0640      = (1'b1) && (1'bx);
  localparam BinaryTest_0641      = (1'b1) && (1'bz);
  localparam BinaryTest_0642      = (1'bx) && (1'b0);
  localparam BinaryTest_0643      = (1'bx) && (1'b1);
  localparam BinaryTest_0644      = (1'bx) && (1'bx);
  localparam BinaryTest_0645      = (1'bx) && (1'bz);
  localparam BinaryTest_0646      = (1'bz) && (1'b0);
  localparam BinaryTest_0647      = (1'bz) && (1'b1);
  localparam BinaryTest_0648      = (1'bz) && (1'bx);
  localparam BinaryTest_0649      = (1'bz) && (1'bz);
  localparam BinaryTest_0650      = (1'b0) || (1'b0);
  localparam BinaryTest_0651      = (1'b0) || (1'b1);
  localparam BinaryTest_0652      = (1'b0) || (1'bx);
  localparam BinaryTest_0653      = (1'b0) || (1'bz);
  localparam BinaryTest_0654      = (1'b1) || (1'b0);
  localparam BinaryTest_0655      = (1'b1) || (1'b1);
  localparam BinaryTest_0656      = (1'b1) || (1'bx);
  localparam BinaryTest_0657      = (1'b1) || (1'bz);
  localparam BinaryTest_0658      = (1'bx) || (1'b0);
  localparam BinaryTest_0659      = (1'bx) || (1'b1);
  localparam BinaryTest_0660      = (1'bx) || (1'bx);
  localparam BinaryTest_0661      = (1'bx) || (1'bz);
  localparam BinaryTest_0662      = (1'bz) || (1'b0);
  localparam BinaryTest_0663      = (1'bz) || (1'b1);
  localparam BinaryTest_0664      = (1'bz) || (1'bx);
  localparam BinaryTest_0665      = (1'bz) || (1'bz);
  localparam BinaryTest_0666      = (shortreal'(1.5)) + (4'b1x1z);
  // localparam BinaryTest_0225      = (int'(64'd2147483648)) >>> (int'(1));  // disabled case
  // localparam BinaryTest_0255      = (longint'(64'd9223372036854775808)) >>> (longint'(1));  // disabled case
  // localparam BinaryTest_0345      = (/*Reg*/ 255) << (/*Reg*/ 4);  // disabled case
  // localparam BinaryTest_0344      = (/*Reg*/ 1) << (/*Reg*/ 1);  // disabled case
  // localparam BinaryTest_0346      = (/*Reg*/ 15) << (/*Reg*/ 8);  // disabled case
  // localparam BinaryTest_0347      = (/*Reg*/ 128) >> (/*Reg*/ 1);  // disabled case
  // localparam BinaryTest_0348      = (/*Reg*/ 128) >>> (/*Reg*/ 1);  // disabled case
  // localparam BinaryTest_0349      = (/*Reg*/ 2) <<< (/*Reg*/ 3);  // disabled case
  // localparam BinaryTest_0350      = (/*Reg*/ 8'b1x01_0000) >> (/*Reg*/ 4);  // disabled case
  // localparam BinaryTest_0351      = (/*Reg*/ 1'bz) << (/*Reg*/ 1);  // disabled case
  // localparam BinaryTest_0352      = (/*Reg*/ 255) >> (/*Reg*/ 8);  // disabled case
  // localparam BinaryTest_0353      = (/*Reg*/ -1) << (/*Reg*/ 2);  // disabled case
  // localparam BinaryTest_0354      = (/*Reg*/ -1) <<< (/*Reg*/ 7);  // disabled case
  // localparam BinaryTest_0355      = (/*Reg*/ 0) >> (/*Reg*/ 5);  // disabled case
  // localparam BinaryTest_0356      = (/*Reg*/ 255) >>> (/*Reg*/ 4);  // disabled case
  // localparam BinaryTest_0357      = (/*Net*/ 1) << (/*Net*/ 1);  // disabled case
  // localparam BinaryTest_0358      = (/*Net*/ 255) << (/*Net*/ 4);  // disabled case
  // localparam BinaryTest_0359      = (/*Net*/ 255) << (/*Net*/ 8);  // disabled case
  // localparam BinaryTest_0360      = (/*Net*/ 128) >> (/*Net*/ 1);  // disabled case
  // localparam BinaryTest_0361      = (/*Net*/ 128) >>> (/*Net*/ 1);  // disabled case
  // localparam BinaryTest_0362      = (/*Net*/ 2) <<< (/*Net*/ 3);  // disabled case
  // localparam BinaryTest_0363      = (/*Net*/ 8'b1x01_0000) >> (/*Net*/ 4);  // disabled case
  // localparam BinaryTest_0364      = (/*Net*/ 1'bz) << (/*Net*/ 1);  // disabled case
  // localparam BinaryTest_0365      = (/*Net*/ 16711680) >> (/*Net*/ 8);  // disabled case
  // localparam BinaryTest_0366      = (/*Net*/ 0) << (/*Net*/ 10);  // disabled case
  // localparam BinaryTest_0367      = (/*Net*/ 1) >> (/*Net*/ -1);  // disabled case
  // localparam BinaryTest_0368      = (/*Net*/ -1) >>> (/*Net*/ 4);  // disabled case
  // localparam BinaryTest_0369      = (/*Net*/ 1) << (/*Net*/ 0);  // disabled case
  // localparam BinaryTest_0370      = (/*Net*/ 255) >> (/*Net*/ 8);  // disabled case
  // localparam BinaryTest_0147      = (/*Reg*/ 255) && (/*Reg*/ 1);  // disabled case
  // localparam BinaryTest_0148      = (/*Net*/ 0) && (/*Net*/ 170);  // disabled case
  // localparam BinaryTest_0170      = (/*Reg*/ 255) & (/*Reg*/ 15);  // disabled case
  // localparam BinaryTest_0171      = (/*Net*/ 170) & (/*Net*/ 85);  // disabled case
  // localparam BinaryTest_0172      = (/*Net*/ 170) & (/*Net*/ 85);  // disabled case
  // localparam BinaryTest_0173      = (/*Net*/ 1'bz) & (/*Net*/ 1'b1);  // disabled case
  // localparam BinaryTest_0160      = (/*Reg*/ 128) || (/*Reg*/ 0);  // disabled case
  // localparam BinaryTest_0161      = (/*Net*/ 1'bz) || (/*Net*/ 1'bz);  // disabled case
  // localparam BinaryTest_0192      = (/*Reg*/ 255) ^ (/*Reg*/ 15);  // disabled case
  // localparam BinaryTest_0193      = (/*Net*/ 1'bz) ^ (/*Net*/ 1'b1);  // disabled case
  // localparam BinaryTest_0201      = (/*Reg*/ 255) ~^ (/*Reg*/ 15);  // disabled case
  // localparam BinaryTest_0202      = (/*Net*/ 170) ~^ (/*Net*/ 85);  // disabled case
  // localparam BinaryTest_0203      = (/*Net*/ 1'bz) ~^ (/*Net*/ 1'b0);  // disabled case
  // localparam BinaryTest_0209      = (/*Net*/ -1) & (/*Net*/ -2);  // disabled case
  // localparam BinaryTest_0211      = (/*Reg*/ -8) | (/*Reg*/ -1);  // disabled case
  // localparam BinaryTest_0288      = (/*TimeTypespec*/ 1ns) << (time'(1));  // disabled case
  // localparam BinaryTest_0287      = (time'(0)) << (time'(4));  // disabled case
  // localparam BinaryTest_0289      = (/*TimeTypespec*/ 10us) << (time'(8));  // disabled case
  // localparam BinaryTest_0290      = (/*TimeTypespec*/ 1000ps) >> (time'(3));  // disabled case
  // localparam BinaryTest_0291      = (/*TimeTypespec*/ 1s) << (time'(64));  // disabled case
  // localparam BinaryTest_0292      = (/*TimeTypespec*/ 5ns) >> (time'(-1));  // disabled case
  // localparam BinaryTest_0293      = (/*TimeTypespec*/ 8ns) >>> (time'(3));  // disabled case
  // localparam BinaryTest_0294      = (/*TimeTypespec*/ 2ns) <<< (time'(2));  // disabled case
  // localparam BinaryTest_0295      = (/*TimeTypespec*/ 4ps) << (time'(2));  // disabled case
  // localparam BinaryTest_0296      = (time'(0)) >> (time'(7));  // disabled case
  // localparam BinaryTest_0297      = (time'(1000000000)) << (time'(-1));  // disabled case
  // localparam BinaryTest_0298      = (time'(64'd4294901760)) >>> (time'(16));  // disabled case
  // localparam BinaryTest_0299      = (time'(1)) << (time'(4));  // disabled case
  // localparam BinaryTest_0300      = (/*TimeTypespec*/ 10ns) >> (time'(2));  // disabled case
  // localparam BinaryTest_0043      = (int'(10)) / (int'(0));  // disabled case
  // localparam BinaryTest_0044      = (unsigned'(int'(10))) / (unsigned'(int'(0)));  // disabled case
  // localparam BinaryTest_0045      = (longint'(2147483647)) / (longint'(0));  // disabled case
  // localparam BinaryTest_0046      = (integer'(64'd1000000000000)) / (integer'(0));  // disabled case
  // localparam BinaryTest_0047      = (2'sb16) / (1'sb0);  // disabled case
  // localparam BinaryTest_0048      = (10.0) / (0.0);  // disabled case
  // localparam BinaryTest_0049      = (shortreal'((-3.5))) / (shortreal'(0.0));  // disabled case
  // localparam BinaryTest_0050      = (time'(1000)) / (time'(0));  // disabled case
  // localparam BinaryTest_0072      = (int'(10)) % (int'(0));  // disabled case
  // localparam BinaryTest_0073      = (5.5) % (0.0);  // disabled case
  // localparam BinaryTest_0074      = (time'(55)) % (time'(0));  // disabled case
  // localparam BinaryTest_0666      = (shortreal'(1.5)) + (4'b1x1z);  // disabled case
  localparam ConcatTest_0001      = {24'b1010, 24'b0011};
  localparam CastTest_0001        = real'(10);
  localparam ReplicationTest_0001 = {2{24'b0011}};
  localparam ReplicationTest_0002 = {1{8'bx}};
  localparam ConditionalTest_0001 = 1 ? 4'b0101 : 4'b1111;
  localparam CaseEqTest_0001      = 4'b1010 === 4'b1010;
  localparam CaseEqTest_0002      = 5'b1x010 === 5'b10010;
  localparam CaseNeqTest_0001     = 4'b1010 !== 4'b1010;
  localparam CaseNeqTest_0002     = 5'bx1001 !== 5'b10001;

  // Sec 10.9.1: a default key in an assignment pattern fills every element.
  localparam logic [3:0] TaggedPatternTest_0001 [3:0] = '{default: 4'b0};
endmodule
