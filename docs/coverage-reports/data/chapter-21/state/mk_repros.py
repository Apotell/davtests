import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_display_format_literal'] = r'''module top;
  int a;
  initial begin
    $display("%d", a);        // legal (control)
    $display("%m %l %%");     // legal: %m, %l and %% take no argument (control)
    $display("%k", a);        // illegal: undefined format specifier
    $display("%d");           // illegal: no argument for %d
    $display("%d %d", a);     // illegal: no argument for the second %d
  end
endmodule
'''
R['r02_display_unpacked_aggregate'] = r'''module top;
  int a;
  int arr [3];
  byte bq [4];
  string s;
  initial begin
    $display(a);              // legal (control)
    $display(bq);             // legal: unpacked array of byte is a character string (control)
    $display(s);              // legal (control)
    $display(arr);            // illegal: unpacked array of int, no format specification
    $display("%d", arr);      // illegal: %d with an unpacked aggregate
  end
endmodule
'''
R['r03_display_family_forms'] = r'''module top;
  int a;
  initial begin
    $display;                 // legal (control)
    $write;                   // legal (control)
    $monitoron;               // legal (control)
    $monitoroff;              // legal (control)
    $monitoron(1);            // illegal: Syntax 21-3 gives $monitoron no argument list
    $monitoroff(a);           // illegal: Syntax 21-3 gives $monitoroff no argument list
  end
endmodule
'''
R['r04_fopen_fclose_args'] = r'''module top;
  int fd;
  int mcd;
  initial begin
    fd = $fopen("a.txt", "w");  // legal (control)
    mcd = $fopen("a.txt");      // legal (control)
    $fclose(fd);                // legal (control)
    fd = $fopen();              // illegal: filename is required
    fd = $fopen("a", "w", 1);   // illegal: at most filename and type
    $fclose();                  // illegal: a descriptor is required
    $fclose(fd, mcd);           // illegal: one argument
    fd = $fopen("a.txt", "q");  // illegal: "q" is not one of the types of Table 21-6
  end
endmodule
'''
R['r05_file_output_args'] = r'''module top;
  int fd;
  initial begin
    $fdisplay(fd);            // legal: the argument list after the descriptor is optional (control)
    $fwrite(fd, "x");         // legal (control)
    $fdisplay();              // illegal: the descriptor is required
    $fwrite();                // illegal: the descriptor is required
    $fmonitor();              // illegal: the descriptor is required
    $fstrobe();               // illegal: the descriptor is required
  end
endmodule
'''
R['r06_string_formatting'] = r'''module top;
  int a;
  string s;
  logic [63:0] v;
  initial begin
    $swrite(s, "x=%d", a);    // legal (control)
    $sformat(s, "x=%d", a);   // legal (control)
    s = $sformatf("x=%d", a); // legal (control)
    $sformat(s);              // illegal: the format argument is required
    $sformat(1, "x");         // illegal: the output argument is a variable
    $swrite();                // illegal: the output variable is required
    s = $sformatf();          // illegal: the format argument is required
    $sformat(s, "%d");        // compile-time error permitted: format needs an argument
  end
endmodule
'''
R['r07_file_read_arity'] = r'''module top;
  int fd;
  int c;
  string s;
  initial begin
    c = $fgetc(fd);           // legal (control)
    c = $ungetc(1, fd);       // legal (control)
    c = $fgets(s, fd);        // legal (control)
    c = $fscanf(fd, "%d", c); // legal (control)
    c = $sscanf(s, "%d", c);  // legal (control)
    c = $fread(c, fd);        // legal (control)
    c = $fgetc();             // illegal: the descriptor is required
    c = $fgetc(fd, 1);        // illegal: one argument
    c = $ungetc(1);           // illegal: two arguments
    c = $fgets(s);            // illegal: two arguments
    c = $fscanf(fd);          // illegal: descriptor and format
    c = $sscanf(s);           // illegal: string and format
    c = $fread(c);            // illegal: destination and descriptor
  end
endmodule
'''
R['r08_file_position_error_eof'] = r'''module top;
  int fd;
  int c;
  string s;
  initial begin
    c = $ftell(fd);           // legal (control)
    c = $fseek(fd, 0, 0);     // legal (control)
    c = $rewind(fd);          // legal (control)
    c = $ferror(fd, s);       // legal (control)
    c = $feof(fd);            // legal (control)
    $fflush(fd);              // legal (control)
    $fflush;                  // legal: no argument (control)
    c = $ftell();             // illegal: the descriptor is required
    c = $fseek(fd, 1);        // illegal: three arguments
    c = $rewind();            // illegal: the descriptor is required
    c = $ferror(fd);          // illegal: descriptor and string
    c = $feof();              // illegal: the descriptor is required
    $fflush(fd, fd);          // illegal: at most one argument
  end
endmodule
'''
R['r09_readmem_args'] = r'''module top;
  logic [7:0] mem [0:15];
  int x;
  initial begin
    $readmemb("f.mem", mem);          // legal (control)
    $readmemh("f.mem", mem, 0, 7);    // legal (control)
    $readmemb("f.mem");               // illegal: the memory is required
    $readmemh("f.mem", mem, 0, 7, 9); // illegal: at most start and finish addresses
    $readmemb("f.mem", x);            // illegal: the memory is an unpacked array
  end
endmodule
'''
R['r10_writemem'] = r'''module top;
  logic [7:0] mem [0:15];
  int x;
  initial begin
    $writememb("o.mem", mem);          // legal (control)
    $writememh("o.mem", mem, 0, 7);    // legal (control)
    $writememb("o.mem");               // illegal: the memory is required
    $writememh("o.mem", mem, 0, 7, 9); // illegal: at most start and finish addresses
    $writememb("o.mem", x);            // illegal: the memory is an unpacked array
  end
endmodule
'''
R['r11_plusargs'] = r'''module top;
  integer i;
  string s;
  initial begin
    if ($test$plusargs("A")) i = 1;           // legal (control)
    if ($value$plusargs("A=%d", i)) i = 2;    // legal (control)
    if ($value$plusargs("B=%s", s)) i = 3;    // legal (control)
    if ($test$plusargs()) i = 4;              // illegal: one argument
    if ($test$plusargs("A", "B")) i = 5;      // illegal: one argument
    if ($value$plusargs("A=%d")) i = 6;       // illegal: a destination variable is required
    if ($value$plusargs("A=%q", i)) i = 7;    // illegal: %q is not a valid format string
  end
endmodule
'''
R['r12_dump_control_args'] = r'''module top;
  int a;
  initial begin
    $dumpfile("a.vcd");       // legal (control)
    $dumpvars;                // legal (control)
    $dumpvars(0, top);        // legal (control)
    $dumpoff;                 // legal (control)
    $dumpon;                  // legal (control)
    $dumpall;                 // legal (control)
    $dumplimit(1000);         // legal (control)
    $dumpflush;               // legal (control)
    $dumpfile("a", "b");      // illegal: one argument
    $dumpoff(1);              // illegal: no argument
    $dumpon(1);               // illegal: no argument
    $dumpall(1);              // illegal: no argument
    $dumplimit();             // illegal: the file size is required
    $dumplimit(1, 2);         // illegal: one argument
    $dumpflush(1);            // illegal: no argument
  end
endmodule
'''
R['r13_dumpports_args'] = r'''module top;
  string f = "a.vcd";
  initial begin
    $dumpports(top, f);         // legal (control)
    $dumpports;                 // legal: all arguments are optional (control)
    $dumpportsoff(f);           // legal (control)
    $dumpportson(f);            // legal (control)
    $dumpportsall(f);           // legal (control)
    $dumpportslimit(100, f);    // legal (control)
    $dumpportsflush(f);         // legal (control)
    $dumpports("top", f);       // illegal: a string literal is not a module identifier
    $dumpportslimit();          // illegal: the file size is required
    $dumpportsoff(f, f);        // illegal: one argument
    $dumpportsall(f, f);        // illegal: one argument
  end
endmodule
'''
R['r14_dump_undefined_names'] = r'''module top;
  int a;
  string f = "a.vcd";
  initial begin
    $dumpvars(0, top);          // legal (control)
    $dumpvars(0, a);            // legal: a variable (control)
    $dumpvars(0, nosuch);       // illegal: neither a module nor a variable
    $dumpports(nosuch, f);      // illegal: not a module
    $dumpports(a, f);           // illegal: a variable is not a module
  end
endmodule
'''
R['r15_scan_unpacked_destination'] = r'''module top;
  int fd;
  int c;
  int arr [2];
  string s;
  initial begin
    c = $fscanf(fd, "%d", c);   // legal (control)
    c = $sscanf(s, "%d", c);    // legal (control)
    c = $fscanf(fd, "%d", arr); // illegal: %d with an unpacked aggregate
    c = $sscanf(s, "%d", arr);  // illegal: %d with an unpacked aggregate
  end
endmodule
'''
R['r16_format_specs'] = r'''module top;
  typedef struct { int x; int y; } st_t;
  st_t st;
  wire w;
  wire [3:0] vec;
  int a;
  real r;
  initial begin
    $display("%p %0p", st, st);   // legal (control)
    $display("%v", w);            // legal: a scalar reference (control)
    $display("%e %f %g", r, r, r);// legal (control)
    $display("%0d %5d %h %b %o %c %u %z", a, a, a, a, a, a, a, a); // legal (control)
    $display("%v", vec);          // illegal: %v needs a scalar reference
    $display("%s");               // illegal: no argument for %s
  end
endmodule
'''
R['r17_tasks_used_as_functions'] = r'''module top;
  int fd;
  int x;
  string s;
  initial begin
    $fgets(s, fd);            // legal: a function called as a statement (control)
    $fseek(fd, 0, 0);         // legal: a function called as a statement (control)
    x = $fclose(fd);          // illegal: $fclose is a task
    x = $fdisplay(fd);        // illegal: $fdisplay is a task
    x = $dumpfile("a.vcd");   // illegal: $dumpfile is a task
    x = $fflush();            // illegal: $fflush is a task
  end
endmodule
'''
R['r18_readmem_dimensions'] = r'''module top;
  logic [7:0] m2 [0:3][0:3];
  int dq [];
  int q [$];
  int aa_i [int];
  int aa_s [string];
  initial begin
    $readmemh("f.mem", m2);                 // legal (control)
    $readmemh("f.mem", m2[1]);              // legal: higher dimension given as an index (control)
    $readmemh("f.mem", m2[1][0:3]);         // legal: lowest dimension as a slice (control)
    $readmemh("f.mem", dq);                 // legal: dynamic array (control)
    $readmemh("f.mem", q);                  // legal: queue (control)
    $readmemh("f.mem", aa_i);               // legal: integral index (control)
    $readmemh("f.mem", m2[0:1]);            // illegal: a higher dimension given as a range
    $readmemh("f.mem", m2[1][0:3], 0, 9);   // illegal: finish address outside the slice
    $readmemh("f.mem", aa_s);               // illegal: associative array with a string index
  end
endmodule
'''
R['r19_dumpports_unique'] = r'''module m;
endmodule
module top;
  string f = "a.vcd";
  string g = "b.vcd";
  m m1();
  initial begin
    $dumpports(top, f);         // legal (control)
    $dumpports(m1, g);          // legal: a different scope and file (control)
    $dumpports(top, top, f);    // illegal: a scope appears twice in one scope_list
    $dumpports(top, g);         // illegal: top was already given to an earlier call
    $dumpports(m1, f);         // illegal: the file name f was already used
  end
endmodule
'''
R['r20_fread_memory_form'] = r'''module top;
  int fd;
  int c;
  logic [7:0] mem [0:3];
  initial begin
    c = $fread(mem, fd);            // legal (control)
    c = $fread(mem, fd, 1);         // legal (control)
    c = $fread(mem, fd, 1, 2);      // legal (control)
    c = $fread(mem, fd, , 2);       // legal: start omitted (control)
    c = $fread(mem, fd, 1, 2, 3);   // illegal: at most start and count
  end
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-21/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '21', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
