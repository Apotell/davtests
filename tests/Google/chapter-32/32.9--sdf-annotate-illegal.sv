/*
:name: 32.9--sdf-annotate-illegal
:description: $sdf_annotate calls outside Syntax 32-1
:tags: 32.9
*/

// Syntax 32-1 (32.9): sdf_file is required and at most seven arguments follow
// the task name:
//   $sdf_annotate ( sdf_file [ , [ module_instance ] [ , [ "config_file" ]
//   [ , [ "log_file" ] [ , [ "mtm_spec" ] [ , [ "scale_factors" ]
//   [ , [ "scale_type" ] ] ] ] ] ] ] ) ;
module leaf;
endmodule

module top;
  leaf u1();
  initial begin
    $sdf_annotate("a.sdf", u1, "c.cfg", "a.log", "MAXIMUM", "1.0:1.0:1.0", "FROM_MTM", "x");
    $sdf_annotate(, u1);
  end
endmodule
