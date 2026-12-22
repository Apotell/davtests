package std;

class mailbox #(type T = int);

  function new (int bound = 0); endfunction
  function int num(); endfunction
  task put (T message); endtask
  function int try_put (T message); endfunction
  task get (ref T message); endtask
  function int try_get (ref T message); endfunction
  task peek (ref T message); endtask
  function int try_peek(ref T message); endfunction

endclass

class process;

  typedef enum { FINISHED, RUNNING, WAITING, SUSPENDED, KILLED } state;

  static function process self(); endfunction
  function state status(); endfunction
  function void kill(); endfunction
  task await(); endtask
  function void suspend(); endfunction
  function void resume(); endfunction
  function void srandom(int seed); endfunction
  function string get_randstate(); endfunction
  function void set_randstate(string state); endfunction

endclass

class semaphore;

  function new(int keyCount = 0 ); endfunction
  function void put(int keyCount = 1); endfunction
  task get(int keyCount = 1); endtask
  function int try_get(int keyCount = 1); endfunction

endclass

class weak_reference #(type T = int);

  function new(T referent); endfunction
  function T get(); endfunction
  function void clear(); endfunction
  static function longint get_id(T obj); endfunction

endclass

function int randomize(); endfunction

endpackage

task #~@\$assertcontrol #~@(); endtask
task #~@\$assertfailoff #~@(); endtask
task #~@\$assertfailon #~@(); endtask
task #~@\$assertkill #~@(); endtask
task #~@\$assertnonvacuouson #~@(); endtask
task #~@\$assertoff #~@(); endtask
task #~@\$asserton #~@(); endtask
task #~@\$assertpassoff #~@(); endtask
task #~@\$assertpasson #~@(); endtask
task #~@\$assertvacuousoff #~@(); endtask
task #~@\$async$and$array #~@(); endtask
task #~@\$async$and$plane #~@(); endtask
task #~@\$async$nand$array #~@(); endtask
task #~@\$async$nand$plane #~@(); endtask
task #~@\$async$nor$array #~@(); endtask
task #~@\$async$nor$plane #~@(); endtask
task #~@\$async$or$array #~@(); endtask
task #~@\$async$or$plane #~@(); endtask
task #~@\$display #~@(); endtask
task #~@\$displayb #~@(); endtask
task #~@\$displayh #~@(); endtask
task #~@\$displayo #~@(); endtask
task #~@\$dumpall #~@(); endtask
task #~@\$dumpfile #~@(); endtask
task #~@\$dumpflush #~@(); endtask
task #~@\$dumplimit #~@(); endtask
task #~@\$dumpoff #~@(); endtask
task #~@\$dumpon #~@(); endtask
task #~@\$dumpports #~@(); endtask
task #~@\$dumpportsall #~@(); endtask
task #~@\$dumpportsflush #~@(); endtask
task #~@\$dumpportslimit #~@(); endtask
task #~@\$dumpportsoff #~@(); endtask
task #~@\$dumpportson #~@(); endtask
task #~@\$dumpvars #~@(); endtask
task #~@\$error #~@(); endtask
task #~@\$exit #~@(); endtask
task #~@\$fatal #~@(); endtask
task #~@\$fclose #~@(); endtask
task #~@\$fdisplay #~@(); endtask
task #~@\$fdisplayb #~@(); endtask
task #~@\$fdisplayh #~@(); endtask
task #~@\$fdisplayo #~@(); endtask
task #~@\$fflush #~@(); endtask
task #~@\$finish #~@(); endtask
task #~@\$fmonitor #~@(); endtask
task #~@\$fmonitorb #~@(); endtask
task #~@\$fmonitorh #~@(); endtask
task #~@\$fmonitoro #~@(); endtask
task #~@\$fstrobe #~@(); endtask
task #~@\$fstrobeb #~@(); endtask
task #~@\$fstrobeh #~@(); endtask
task #~@\$fstrobeo #~@(); endtask
task #~@\$fullskew #~@(); endtask
task #~@\$fwrite #~@(); endtask
task #~@\$fwriteb #~@(); endtask
task #~@\$fwriteh #~@(); endtask
task #~@\$fwriteo #~@(); endtask
task #~@\$hold #~@(); endtask
task #~@\$info #~@(); endtask
task #~@\$load_coverage_db #~@(); endtask
task #~@\$monitor #~@(); endtask
task #~@\$monitorb #~@(); endtask
task #~@\$monitorh #~@(); endtask
task #~@\$monitoro #~@(); endtask
task #~@\$monitoroff #~@(); endtask
task #~@\$monitoron #~@(); endtask
task #~@\$nochange #~@(); endtask
task #~@\$period #~@(); endtask
task #~@\$printtimescale #~@(); endtask
task #~@\$q_add #~@(); endtask
task #~@\$q_exam #~@(); endtask
task #~@\$q_initialize #~@(); endtask
task #~@\$q_remove #~@(); endtask
task #~@\$readmemb #~@(); endtask
task #~@\$readmemh #~@(); endtask
task #~@\$recovery #~@(); endtask
task #~@\$recrem #~@(); endtask
task #~@\$removal #~@(); endtask
task #~@\$sdf_annotate #~@(); endtask
task #~@\$set_coverage_db_name #~@(); endtask
task #~@\$setup #~@(); endtask
task #~@\$setuphold #~@(); endtask
task #~@\$sformat #~@(); endtask
task #~@\$skew #~@(); endtask
task #~@\$stop #~@(); endtask
task #~@\$strobe #~@(); endtask
task #~@\$strobeb #~@(); endtask
task #~@\$strobeh #~@(); endtask
task #~@\$strobeo #~@(); endtask
task #~@\$swrite #~@(); endtask
task #~@\$swriteb #~@(); endtask
task #~@\$swriteh #~@(); endtask
task #~@\$swriteo #~@(); endtask
task #~@\$sync$and$array #~@(); endtask
task #~@\$sync$and$plane #~@(); endtask
task #~@\$sync$nand$array #~@(); endtask
task #~@\$sync$nand$plane #~@(); endtask
task #~@\$sync$nor$array #~@(); endtask
task #~@\$sync$nor$plane #~@(); endtask
task #~@\$sync$or$array #~@(); endtask
task #~@\$sync$or$plane #~@(); endtask
task #~@\$timeformat #~@(); endtask
task #~@\$timeskew #~@(); endtask
task #~@\$warning #~@(); endtask
task #~@\$width #~@(); endtask
task #~@\$write #~@(); endtask
task #~@\$writeb #~@(); endtask
task #~@\$writeh #~@(); endtask
task #~@\$writememb #~@(); endtask
task #~@\$writememh #~@(); endtask
task #~@\$writeo #~@(); endtask

function real #~@\$acos #~@(); endfunction
function real #~@\$acosh #~@(); endfunction
function real #~@\$asin #~@(); endfunction
function real #~@\$asinh #~@(); endfunction
function real #~@\$atan #~@(); endfunction
function real #~@\$atan2 #~@(); endfunction
function real #~@\$atanh #~@(); endfunction
function integer #~@\$bits #~@(); endfunction
function real #~@\$bitstoreal #~@(); endfunction
function shortreal #~@\$bitstoshortreal #~@(); endfunction
function int #~@\$cast #~@(); endfunction
function real #~@\$ceil #~@(); endfunction
function bit #~@\$changed #~@(); endfunction
function bit #~@\$changed_gclk #~@(); endfunction
function bit #~@\$changing_gclk #~@(); endfunction
function integer #~@\$clog2 #~@(); endfunction
function real #~@\$cos #~@(); endfunction
function real #~@\$cosh #~@(); endfunction
function int #~@\$countbits #~@(); endfunction
function int #~@\$countones #~@(); endfunction
function integer #~@\$coverage_control #~@(); endfunction
function integer #~@\$coverage_get #~@(); endfunction
function integer #~@\$coverage_get_max #~@(); endfunction
function integer #~@\$coverage_merge #~@(); endfunction
function integer #~@\$coverage_save #~@(); endfunction
function integer #~@\$dimensions #~@(); endfunction
function integer #~@\$dist_chi_square #~@(); endfunction
function integer #~@\$dist_erlang #~@(); endfunction
function integer #~@\$dist_exponential #~@(); endfunction
function integer #~@\$dist_normal #~@(); endfunction
function integer #~@\$dist_poisson #~@(); endfunction
function integer #~@\$dist_t #~@(); endfunction
function integer #~@\$dist_uniform #~@(); endfunction
function real #~@\$exp #~@(); endfunction
function bit #~@\$falling_gclk #~@(); endfunction
function bit #~@\$fell #~@(); endfunction
function bit #~@\$fell_gclk #~@(); endfunction
function integer #~@\$feof #~@(); endfunction
function integer #~@\$ferror #~@(); endfunction
function integer #~@\$fgetc #~@(); endfunction
function integer #~@\$fgets #~@(); endfunction
function real #~@\$floor #~@(); endfunction
function integer #~@\$fopen #~@(); endfunction
function integer #~@\$fread #~@(); endfunction
function integer #~@\$fscanf #~@(); endfunction
function integer #~@\$fseek #~@(); endfunction
function integer #~@\$ftell #~@(); endfunction
function #~@\$future_gclk #~@(); endfunction
function real #~@\$get_coverage #~@(); endfunction
function integer #~@\$high #~@(); endfunction
function real #~@\$hypot #~@(); endfunction
function integer #~@\$increment #~@(); endfunction
function bit #~@\$isunbounded #~@(); endfunction
function bit #~@\$isunknown #~@(); endfunction
function real #~@\$itor #~@(); endfunction
function integer #~@\$left #~@(); endfunction
function real #~@\$ln #~@(); endfunction
function real #~@\$log10 #~@(); endfunction
function integer #~@\$low #~@(); endfunction
function bit #~@\$onehot #~@(); endfunction
function bit #~@\$onehot0 #~@(); endfunction
function #~@\$past #~@(); endfunction
function #~@\$past_gclk #~@(); endfunction
function real #~@\$pow #~@(); endfunction
function integer #~@\$q_full #~@(); endfunction
function integer #~@\$random #~@(); endfunction
function real #~@\$realtime #~@(); endfunction
function bit [63:0] #~@\$realtobits #~@(); endfunction
function integer #~@\$rewind #~@(); endfunction
function integer #~@\$right #~@(); endfunction
function bit #~@\$rising_gclk #~@(); endfunction
function bit #~@\$rose #~@(); endfunction
function bit #~@\$rose_gclk #~@(); endfunction
function integer #~@\$rtoi #~@(); endfunction
function #~@\$sampled #~@(); endfunction
function string #~@\$sformatf #~@(); endfunction
function bit [31:0] #~@\$shortrealtobits #~@(); endfunction
function #~@\$signed #~@(); endfunction
function real #~@\$sin #~@(); endfunction
function real #~@\$sinh #~@(); endfunction
function integer #~@\$size #~@(); endfunction
function real #~@\$sqrt #~@(); endfunction
function integer #~@\$sscanf #~@(); endfunction
function string #~@\$stacktrace #~@(); endfunction
function bit #~@\$stable #~@(); endfunction
function bit #~@\$stable_gclk #~@(); endfunction
function bit #~@\$steady_gclk #~@(); endfunction
function int #~@\$stime #~@(); endfunction
function int #~@\$system #~@(); endfunction
function real #~@\$tan #~@(); endfunction
function real #~@\$tanh #~@(); endfunction
function integer #~@\$test$plusargs #~@(); endfunction
function time #~@\$time #~@(); endfunction
function integer #~@\$timeprecision #~@(); endfunction
function integer #~@\$timeunit #~@(); endfunction
function string #~@\$typename #~@(); endfunction
function integer #~@\$ungetc #~@(); endfunction
function integer #~@\$unpacked_dimensions #~@(); endfunction
function #~@\$unsigned #~@(); endfunction
function int unsigned #~@\$urandom #~@(); endfunction
function int unsigned #~@\$urandom_range #~@(); endfunction
function integer #~@\$value$plusargs #~@(); endfunction

package #~@\$builtin #~@;

class EventTypespec;

  function bit triggered(); endfunction

endclass

class EnumTypespec;

  function EnumTypespec first(); endfunction
  function EnumTypespec last(); endfunction
  function EnumTypespec next(int unsigned N = 1); endfunction
  function EnumTypespec prev(int unsigned N = 1); endfunction
  function int num(); endfunction
  function string name(); endfunction

endclass

class StringTypespec;

  function int len(); endfunction
  function void putc(int i, byte c); endfunction
  function byte getc(int i); endfunction
  function string toupper(); endfunction
  function string tolower(); endfunction
  function int compare(string s); endfunction
  function int icompare(string s); endfunction
  function string substr(int i, int j); endfunction
  function integer atoi(); endfunction
  function integer atohex(); endfunction
  function integer atooct(); endfunction
  function integer atobin(); endfunction
  function real atoreal(); endfunction
  function void itoa(integer i); endfunction
  function void hextoa(integer i); endfunction
  function void octtoa(integer i); endfunction
  function void bintoa(integer i); endfunction
  function void realtoa(real r); endfunction

endclass

class ClassDefn;

  function int randomize(); endfunction
  function void pre_randomize(); endfunction
  function void post_randomize(); endfunction
  function int rand_mode(bit on_off = 0); endfunction
  function int constraint_mode(bit on_off = 0); endfunction
  function void srandom(int seed); endfunction
  function string get_randstate(); endfunction
  function void set_randstate(string state); endfunction

endclass

class CoverGroup;

  function void sample(); endfunction
  function void start(); endfunction
  function void stop(); endfunction
  function real get_coverage(); endfunction
  function real get_inst_coverage(); endfunction
  function void set_inst_name(string name); endfunction

endclass

class SequenceDecl;

  function bit triggered(); endfunction
  function bit matched(); endfunction

endclass

class Array #(type T = int);

  // 7.12.1 Array locator methods
  function Queue #(T) find(T item); endfunction
  function Queue #(int) find_index(T item); endfunction
  function T find_first(T item); endfunction
  function int find_first_index(T item); endfunction
  function T find_last(T item); endfunction
  function int find_last_index(T item); endfunction
  function T min(); endfunction
  function T max(); endfunction
  function Queue #(T) #~@\unique #~@(); endfunction
  function Queue #(int) unique_index(); endfunction

  // 7.12.2 Array ordering methods
  function void reverse(); endfunction
  function void sort(); endfunction
  function void rsort(); endfunction
  function void shuffle(); endfunction

  // 7.12.3 Array reduction methods
  function T sum(); endfunction
  function T product(); endfunction
  function T #~@\and #~@(); endfunction
  function T #~@\or #~@(); endfunction
  function T #~@\xor #~@(); endfunction

  // 7.12.5 Array mapping methods
  function Array #(T) map(); endfunction

endclass

class Dynamic #(type T = int);

  // 7.5 Dynamic array methods
  function void delete(); endfunction
  function int size(); endfunction

  // 7.12.1 Array locator methods
  function Queue #(T) find(T item); endfunction
  function Queue #(int) find_index(T item); endfunction
  function T find_first(T item); endfunction
  function int find_first_index(T item); endfunction
  function T find_last(T item); endfunction
  function int find_last_index(T item); endfunction
  function T min(); endfunction
  function T max(); endfunction
  function Queue #(T) #~@\unique #~@(); endfunction
  function Queue #(int) unique_index(); endfunction

  // 7.12.2 Array ordering methods
  function void reverse(); endfunction
  function void sort(); endfunction
  function void rsort(); endfunction
  function void shuffle(); endfunction

  // 7.12.3 Array reduction methods
  function T sum(); endfunction
  function T product(); endfunction
  function T #~@\and #~@(); endfunction
  function T #~@\or #~@(); endfunction
  function T #~@\xor #~@(); endfunction

  // 7.12.5 Array mapping methods
  function Dynamic #(T) map(); endfunction

endclass

class Queue #(type T = int);

  // 7.5 Dynamic array methods
  function int size(); endfunction

  // 7.12.1 Array locator methods
  function Queue #(T) find(T item); endfunction
  function Queue #(int) find_index(T item); endfunction
  function T find_first(T item); endfunction
  function int find_first_index(T item); endfunction
  function T find_last(T item); endfunction
  function int find_last_index(T item); endfunction
  function T min(); endfunction
  function T max(); endfunction
  function Queue #(T) #~@\unique #~@(); endfunction
  function Queue #(int) unique_index(); endfunction

  // 7.12.2 Array ordering methods
  function void reverse(); endfunction
  function void sort(); endfunction
  function void rsort(); endfunction
  function void shuffle(); endfunction

  // 7.12.3 Array reduction methods
  function T sum(); endfunction
  function T product(); endfunction
  function T #~@\and #~@(); endfunction
  function T #~@\or #~@(); endfunction
  function T #~@\xor #~@(); endfunction

  // 7.12.5 Array mapping methods
  function Queue #(T) map(); endfunction

  function void insert(int index, T item); endfunction
  function void delete(int index); endfunction
  function T pop_front(); endfunction
  function T pop_back(); endfunction
  function void push_front(T item); endfunction
  function void push_back(T item); endfunction

endclass

class Map #(type K = int, type V = int);

  // 7.12.1 Array locator methods
  function Queue #(V) find(V item); endfunction
  function Queue #(int) find_index(V item); endfunction
  function V find_first(V item); endfunction
  function int find_first_index(V item); endfunction
  function V find_last(V item); endfunction
  function int find_last_index(V item); endfunction
  function V min(); endfunction
  function V max(); endfunction
  function Queue #(V) #~@\unique #~@(); endfunction
  function Queue #(int) unique_index(); endfunction

  // 7.12.3 Array reduction methods
  function V sum(); endfunction
  function V product(); endfunction
  function V #~@\and #~@(); endfunction
  function V #~@\or #~@(); endfunction
  function V #~@\xor #~@(); endfunction

  // 7.12.5 Array mapping methods
  function Map #(K, V) map(); endfunction

  function int num(); endfunction
  function int size(); endfunction
  function void delete(K index = 0); endfunction
  function int exists(K index); endfunction
  function int first(ref K index); endfunction
  function int last(ref K index); endfunction
  function int next(ref K index); endfunction
  function int prev(ref K index); endfunction

endclass

endpackage

