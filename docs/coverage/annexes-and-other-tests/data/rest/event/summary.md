## Event Coverage

**hlc** `e8b94d329` · **davtests** `1d60d34fe6`

Only events from each test's own source files are counted (FTL, SNT, ERR, WRN). Library files (UVM/OVM), INF/NTE messages, ignored codes (`CacheCapacityExceeded`, `CannotOpenFile`, `FailedToBind`, `GotOrphanNames`, `GotOrphanNodes`, `IllegalPropertyValue`, `InternalError`, `InternalErrorOutOfBound`, `InternalWarning`, `InvalidActualType`, `InvalidName`, `InvalidSelectBaseExpr`, `InvalidSelectIndex`, `InvalidSelectPrefix`, `InvalidSelectRange`, `InvalidSelectWidthExpr`, `MacroSyntaxError`, `NotYetImplemented`, `NotimescaleInfo`, `NullActual`, `NullTypespec`, `ParseError`, `SyntaxError`, `UnescapedCharacterInString`, `UnexpectedTypespec`, `WeakRefNodes`) and the Elab categories are left out. Blacklisted testcases (250) and files (0) (`scripts/event_blacklist.txt`) are left out too.

### Event codes

| | Codes | % of 343 |
|---|---:|---:|
| Event codes defined in HLC | 343 | |
| Event codes produced in HLC logs | 304 | 88.6% |
| Event codes used in CPP test files | 296 | 86.3% |
| **Event codes produced in HLC logs and confirmed by a CPP test** | **293** | **85.4%** |
| Event codes not seen in any log or CPP test file | 36 | 10.5% |

### Events in logs and tests

| | Value | % |
|---|---:|---:|
| Events reported across all HLC log files, checked by CPP | 2,256 / 10,670 | 21.1% |
| Events of tests with a test_*.cpp, checked by that CPP | 2,256 / 2,659 | 84.8% |
| Tests whose every logged event is confirmed by their CPP test | 598 / 1,530 | 39.1% |
| Tests with a test_*.cpp whose every logged event it confirms | 598 / 751 | 79.6% |

| | Tests | Events in logs | FTL | SNT | ERR | WRN | ✅ Checked | 🟡 Not checked |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| With a test_*.cpp | 2524 | 2659 | 15 | 2 | 2270 | 372 | 2256 | 403 |
| Without a test_*.cpp | 3723 | 8011 | 403 | 1 | 6434 | 1173 | - | 8011 |

<details><summary><b>Event codes by compiler stage</b></summary>

| Stage | Codes | ✅ Logged and confirmed | 🟡 Logged, not confirmed | 🔵 Expected by CPP, not logged | ⚫ Not seen anywhere |
|---|---:|---:|---:|---:|---:|
| Comp | 254 | 224 | 1 | 3 | 26 |
| Cmd | 40 | 35 | 3 | 0 | 2 |
| Pp | 31 | 27 | 4 | 0 | 0 |
| Lib | 8 | 3 | 1 | 0 | 4 |
| Parse | 5 | 4 | 0 | 0 | 1 |
| Dev | 5 | 0 | 2 | 0 | 3 |
| **Total** | **343** | **293** | **11** | **3** | **36** |

| | Meaning |
|---|---|
| ✅ **Logged and confirmed** | HLC produces it in a log, and that test's CPP file checks it |
| 🟡 **Logged, not confirmed** | HLC produces it in a log, but no CPP file checks it |
| 🔵 **Expected by CPP, not logged** | A CPP file expects it, but HLC does not produce it yet |
| ⚫ **Not seen anywhere** | Not in any log, and no CPP file expects it |

</details>

### Tests

| Status | Tests |
|---|---:|
| ✅ Every logged event confirmed by its CPP file | 598 |
| 🟡 Some logged events confirmed by its CPP file | 39 |
| 🟠 Has a CPP file, but it confirms no logged event | 113 |
| ⚪ No CPP file, but events in its log | 779 |
| ❌ CPP file and log disagree | 1 |
| No counted events (clean log, or only library / ignored events) | 4,715 |
| ❌ No log file | 2 |
| **Total** | **6,247** |

<details><summary><b>Blacklist (250 entries)</b></summary>

From `scripts/event_blacklist.txt`. A blacklisted test is not counted at all; a blacklisted file's events, and the cpp checks on them, are not counted.

| Kind | Entry | Tests | Events dropped | Checks dropped |
|---|---|---|---:|---:|
| Test | `BuiltinSystemTF/BuiltinSystemTF` | BuiltinSystemTF/BuiltinSystemTF |  |  |
| Test | `Checker/Checker` | Checker/Checker |  |  |
| Test | `Checker/property_sequence_checker` | Checker/property_sequence_checker |  |  |
| Test | `DiffSimpleIncludeAndMacros/DiffSimpleIncludeAndMacros` | DiffSimpleIncludeAndMacros/DiffSimpleIncludeAndMacros |  |  |
| Test | `Directives/Directives` | Directives/Directives |  |  |
| Test | `FileListWithCompressed/FileListWithCompressed` | FileListWithCompressed/FileListWithCompressed |  |  |
| Test | `GenerateAssigns/GenerateAssigns` | GenerateAssigns/GenerateAssigns |  |  |
| Test | `Google/chapter-11/11.3.6--assign_in_expr_inv` | Google/chapter-11/11.3.6--assign_in_expr_inv |  |  |
| Test | `Google/chapter-22/22.10--celldefine-invalid` | Google/chapter-22/22.10--celldefine-invalid |  |  |
| Test | `Google/chapter-22/22.11--pragma-invalid` | Google/chapter-22/22.11--pragma-invalid |  |  |
| Test | `Google/chapter-22/22.12--line-illegal-2` | Google/chapter-22/22.12--line-illegal-2 |  |  |
| Test | `Google/chapter-22/22.12--line-illegal-3` | Google/chapter-22/22.12--line-illegal-3 |  |  |
| Test | `Google/chapter-22/22.12--line-illegal-4` | Google/chapter-22/22.12--line-illegal-4 |  |  |
| Test | `Google/chapter-22/22.12--line-illegal-5` | Google/chapter-22/22.12--line-illegal-5 |  |  |
| Test | `Google/chapter-22/22.5.1--define-expansion_6` | Google/chapter-22/22.5.1--define-expansion_6 |  |  |
| Test | `Google/chapter-22/22.5.1--define-expansion_7` | Google/chapter-22/22.5.1--define-expansion_7 |  |  |
| Test | `Google/chapter-22/22.9--unconnected_drive-invalid-1` | Google/chapter-22/22.9--unconnected_drive-invalid-1 |  |  |
| Test | `Google/chapter-22/22.9--unconnected_drive-invalid-3` | Google/chapter-22/22.9--unconnected_drive-invalid-3 |  |  |
| Test | `Google/chapter-5/5.6--wrong-identifiers` | Google/chapter-5/5.6--wrong-identifiers |  |  |
| Test | `Google/chapter-5/5.6.4--compiler-directives-preprocessor-macro_0` | Google/chapter-5/5.6.4--compiler-directives-preprocessor-macro_0 |  |  |
| Test | `Google/chapter-5/5.6.4--compiler-directives-preprocessor-macro_1` | Google/chapter-5/5.6.4--compiler-directives-preprocessor-macro_1 |  |  |
| Test | `Google/chapter-5/5.7.1--integers-signed-illegal` | Google/chapter-5/5.7.1--integers-signed-illegal |  |  |
| Test | `Google/chapter-5/5.7.2-real-constants-illegal` | Google/chapter-5/5.7.2-real-constants-illegal |  |  |
| Test | `Google/chapter-6/6.9.2--vector_vectored_inv` | Google/chapter-6/6.9.2--vector_vectored_inv |  |  |
| Test | `Google/generic/class/class_test_54` | Google/generic/class/class_test_54 |  |  |
| Test | `Google/sanity` | Google/sanity |  |  |
| Test | `IbexGoogle/IbexGoogle` | IbexGoogle/IbexGoogle |  |  |
| Test | `Icarus/ivltests/binary_nand` | Icarus/ivltests/binary_nand |  |  |
| Test | `Icarus/ivltests/binary_nor` | Icarus/ivltests/binary_nor |  |  |
| Test | `Icarus/ivltests/escape2a` | Icarus/ivltests/escape2a |  |  |
| Test | `Icarus/ivltests/escape2b` | Icarus/ivltests/escape2b |  |  |
| Test | `Icarus/ivltests/pr707` | Icarus/ivltests/pr707 |  |  |
| Test | `NetsAndVariables/Ansi/Checker` | NetsAndVariables/Ansi/Checker |  |  |
| Test | `NetsAndVariables/DefaultNettype/BadArgumentType` | NetsAndVariables/DefaultNettype/BadArgumentType |  |  |
| Test | `NetsAndVariables/DefaultNettype/MissingArgument` | NetsAndVariables/DefaultNettype/MissingArgument |  |  |
| Test | `NetsAndVariables/NonAnsi/Checker` | NetsAndVariables/NonAnsi/Checker |  |  |
| Test | `NetsAndVariables/illegal_construct/AssertionNet` | NetsAndVariables/illegal_construct/AssertionNet |  |  |
| Test | `NetsAndVariables/illegal_construct/ModuleRand` | NetsAndVariables/illegal_construct/ModuleRand |  |  |
| Test | `NetsAndVariables/illegal_construct/ModuleRandc` | NetsAndVariables/illegal_construct/ModuleRandc |  |  |
| Test | `NetsAndVariables/illegal_construct/Package` | NetsAndVariables/illegal_construct/Package |  |  |
| Test | `NetsAndVariables/illegal_construct/ProgramAlways` | NetsAndVariables/illegal_construct/ProgramAlways |  |  |
| Test | `NetsAndVariables/illegal_construct/ProgramAlwaysComb` | NetsAndVariables/illegal_construct/ProgramAlwaysComb |  |  |
| Test | `NetsAndVariables/illegal_construct/ProgramAlwaysFf` | NetsAndVariables/illegal_construct/ProgramAlwaysFf |  |  |
| Test | `NetsAndVariables/illegal_construct/ProgramAlwaysLatch` | NetsAndVariables/illegal_construct/ProgramAlwaysLatch |  |  |
| Test | `Opentitan/Opentitan` | Opentitan/Opentitan |  |  |
| Test | `PpLppdr/PpLppdr` | PpLppdr/PpLppdr |  |  |
| Test | `PreProcMacro/PreProcMacro` | PreProcMacro/PreProcMacro |  |  |
| Test | `Sequence/sequence21` | Sequence/sequence21 |  |  |
| Test | `Sequence/sequence22` | Sequence/sequence22 |  |  |
| Test | `SequenceInst/SequenceInst` | SequenceInst/SequenceInst |  |  |
| Test | `TestMacros/TestMacros` | TestMacros/TestMacros |  |  |
| Test | `UnitTest/UnitTest` | UnitTest/UnitTest |  |  |
| Test | `UtdSV/operators.v` | UtdSV/operators.v |  |  |
| Test | `Verilator/t_array_packed_sysfunct` | Verilator/t_array_packed_sysfunct |  |  |
| Test | `Verilator/t_array_rev` | Verilator/t_array_rev |  |  |
| Test | `Verilator/t_array_type_methods` | Verilator/t_array_type_methods |  |  |
| Test | `Verilator/t_assert_cover` | Verilator/t_assert_cover |  |  |
| Test | `Verilator/t_attr_parenstar` | Verilator/t_attr_parenstar |  |  |
| Test | `Verilator/t_bind2` | Verilator/t_bind2 |  |  |
| Test | `Verilator/t_bitsel_struct2` | Verilator/t_bitsel_struct2 |  |  |
| Test | `Verilator/t_bitsel_struct3` | Verilator/t_bitsel_struct3 |  |  |
| Test | `Verilator/t_case_wild` | Verilator/t_case_wild |  |  |
| Test | `Verilator/t_cast` | Verilator/t_cast |  |  |
| Test | `Verilator/t_clk_concat2` | Verilator/t_clk_concat2 |  |  |
| Test | `Verilator/t_clk_concat5` | Verilator/t_clk_concat5 |  |  |
| Test | `Verilator/t_clk_concat6` | Verilator/t_clk_concat6 |  |  |
| Test | `Verilator/t_const_dec_mixed_bad` | Verilator/t_const_dec_mixed_bad |  |  |
| Test | `Verilator/t_dpi_context` | Verilator/t_dpi_context |  |  |
| Test | `Verilator/t_dpi_display` | Verilator/t_dpi_display |  |  |
| Test | `Verilator/t_dpi_export` | Verilator/t_dpi_export |  |  |
| Test | `Verilator/t_dpi_imp_gen` | Verilator/t_dpi_imp_gen |  |  |
| Test | `Verilator/t_dpi_import` | Verilator/t_dpi_import |  |  |
| Test | `Verilator/t_dpi_open` | Verilator/t_dpi_open |  |  |
| Test | `Verilator/t_dpi_openfirst` | Verilator/t_dpi_openfirst |  |  |
| Test | `Verilator/t_dpi_qw` | Verilator/t_dpi_qw |  |  |
| Test | `Verilator/t_dpi_sys` | Verilator/t_dpi_sys |  |  |
| Test | `Verilator/t_dpi_threads` | Verilator/t_dpi_threads |  |  |
| Test | `Verilator/t_dpi_vams` | Verilator/t_dpi_vams |  |  |
| Test | `Verilator/t_dpi_var` | Verilator/t_dpi_var |  |  |
| Test | `Verilator/t_embed1_child` | Verilator/t_embed1_child |  |  |
| Test | `Verilator/t_embed1_wrap` | Verilator/t_embed1_wrap |  |  |
| Test | `Verilator/t_emit_constw` | Verilator/t_emit_constw |  |  |
| Test | `Verilator/t_enum_large_methods` | Verilator/t_enum_large_methods |  |  |
| Test | `Verilator/t_extend_class` | Verilator/t_extend_class |  |  |
| Test | `Verilator/t_final` | Verilator/t_final |  |  |
| Test | `Verilator/t_flag_parameter` | Verilator/t_flag_parameter |  |  |
| Test | `Verilator/t_for_comma_bad` | Verilator/t_for_comma_bad |  |  |
| Test | `Verilator/t_foreach` | Verilator/t_foreach |  |  |
| Test | `Verilator/t_func_named` | Verilator/t_func_named |  |  |
| Test | `Verilator/t_gen_missing` | Verilator/t_gen_missing |  |  |
| Test | `Verilator/t_hierarchy_identifier` | Verilator/t_hierarchy_identifier |  |  |
| Test | `Verilator/t_inst_missing` | Verilator/t_inst_missing |  |  |
| Test | `Verilator/t_inst_missing_bad` | Verilator/t_inst_missing_bad |  |  |
| Test | `Verilator/t_interface_down_gen` | Verilator/t_interface_down_gen |  |  |
| Test | `Verilator/t_interface_modportlist` | Verilator/t_interface_modportlist |  |  |
| Test | `Verilator/t_lint_bsspace_bad` | Verilator/t_lint_bsspace_bad |  |  |
| Test | `Verilator/t_lint_implicit_def_bad` | Verilator/t_lint_implicit_def_bad |  |  |
| Test | `Verilator/t_lint_in_inc_bad` | Verilator/t_lint_in_inc_bad |  |  |
| Test | `Verilator/t_lint_mod_paren_bad` | Verilator/t_lint_mod_paren_bad |  |  |
| Test | `Verilator/t_lint_pindup_bad` | Verilator/t_lint_pindup_bad |  |  |
| Test | `Verilator/t_lint_pkg_colon_bad` | Verilator/t_lint_pkg_colon_bad |  |  |
| Test | `Verilator/t_lint_rsvd_bad` | Verilator/t_lint_rsvd_bad |  |  |
| Test | `Verilator/t_math_pow` | Verilator/t_math_pow |  |  |
| Test | `Verilator/t_math_pow3` | Verilator/t_math_pow3 |  |  |
| Test | `Verilator/t_math_signed7` | Verilator/t_math_signed7 |  |  |
| Test | `Verilator/t_math_svl` | Verilator/t_math_svl |  |  |
| Test | `Verilator/t_mem_multi_io3` | Verilator/t_mem_multi_io3 |  |  |
| Test | `Verilator/t_mem_multi_ref_bad` | Verilator/t_mem_multi_ref_bad |  |  |
| Test | `Verilator/t_pipe_filter` | Verilator/t_pipe_filter |  |  |
| Test | `Verilator/t_pp_circdef_bad` | Verilator/t_pp_circdef_bad |  |  |
| Test | `Verilator/t_pp_lib_library` | Verilator/t_pp_lib_library |  |  |
| Test | `Verilator/t_preproc` | Verilator/t_preproc |  |  |
| Test | `Verilator/t_preproc_def09` | Verilator/t_preproc_def09 |  |  |
| Test | `Verilator/t_preproc_inc_bad` | Verilator/t_preproc_inc_bad |  |  |
| Test | `Verilator/t_preproc_kwd` | Verilator/t_preproc_kwd |  |  |
| Test | `Verilator/t_preproc_noline` | Verilator/t_preproc_noline |  |  |
| Test | `Verilator/t_preproc_persist` | Verilator/t_preproc_persist |  |  |
| Test | `Verilator/t_preproc_persist2` | Verilator/t_preproc_persist2 |  |  |
| Test | `Verilator/t_preproc_persist_inc` | Verilator/t_preproc_persist_inc |  |  |
| Test | `Verilator/t_preproc_undefineall` | Verilator/t_preproc_undefineall |  |  |
| Test | `Verilator/t_runflag_seed` | Verilator/t_runflag_seed |  |  |
| Test | `Verilator/t_stream3` | Verilator/t_stream3 |  |  |
| Test | `Verilator/t_string` | Verilator/t_string |  |  |
| Test | `Verilator/t_string_type_methods` | Verilator/t_string_type_methods |  |  |
| Test | `Verilator/t_struct_init` | Verilator/t_struct_init |  |  |
| Test | `Verilator/t_struct_param` | Verilator/t_struct_param |  |  |
| Test | `Verilator/t_sv_conditional` | Verilator/t_sv_conditional |  |  |
| Test | `Verilator/t_sv_cpu` | Verilator/t_sv_cpu |  |  |
| Test | `Verilator/t_sv_cpu_code/ports` | Verilator/t_sv_cpu_code/ports |  |  |
| Test | `Verilator/t_sv_cpu_code/rom` | Verilator/t_sv_cpu_code/rom |  |  |
| Test | `Verilator/t_sys_file_basic` | Verilator/t_sys_file_basic |  |  |
| Test | `Verilator/t_sys_fread` | Verilator/t_sys_fread |  |  |
| Test | `Verilator/t_trace_primitive` | Verilator/t_trace_primitive |  |  |
| Test | `Verilator/t_tri_gate` | Verilator/t_tri_gate |  |  |
| Test | `Verilator/t_typedef_signed` | Verilator/t_typedef_signed |  |  |
| Test | `Verilator/t_var_dup_bad` | Verilator/t_var_dup_bad |  |  |
| Test | `Verilator/t_var_ref_bad2` | Verilator/t_var_ref_bad2 |  |  |
| Test | `Verilator/t_var_ref_bad3` | Verilator/t_var_ref_bad3 |  |  |
| Test | `Verilator/t_var_tieout` | Verilator/t_var_tieout |  |  |
| Test | `Verilator/t_var_types` | Verilator/t_var_types |  |  |
| Test | `Verilator/t_vpi_memory` | Verilator/t_vpi_memory |  |  |
| Test | `Verilator/t_vpi_unimpl` | Verilator/t_vpi_unimpl |  |  |
| Test | `Verilator/t_vpi_var` | Verilator/t_vpi_var |  |  |
| Test | `Verilator/t_wire_types` | Verilator/t_wire_types |  |  |
| Test | `Yosys/errors/syntax_err01.v` | Yosys/errors/syntax_err01.v |  |  |
| Test | `Yosys/errors/syntax_err02.v` | Yosys/errors/syntax_err02.v |  |  |
| Test | `Yosys/errors/syntax_err03.v` | Yosys/errors/syntax_err03.v |  |  |
| Test | `Yosys/errors/syntax_err04.v` | Yosys/errors/syntax_err04.v |  |  |
| Test | `Yosys/errors/syntax_err05.v` | Yosys/errors/syntax_err05.v |  |  |
| Test | `Yosys/errors/syntax_err07.v` | Yosys/errors/syntax_err07.v |  |  |
| Test | `Yosys/errors/syntax_err08.v` | Yosys/errors/syntax_err08.v |  |  |
| Test | `Yosys/errors/syntax_err10.v` | Yosys/errors/syntax_err10.v |  |  |
| Test | `Yosys/errors/syntax_err11.v` | Yosys/errors/syntax_err11.v |  |  |
| Test | `YosysTestSuite/arch/common/logic` | YosysTestSuite/arch/common/logic |  |  |
| Test | `YosysTestSuite/arch/common/mul` | YosysTestSuite/arch/common/mul |  |  |
| Test | `YosysTestSuite/arch/xilinx/macc_tb` | YosysTestSuite/arch/xilinx/macc_tb |  |  |
| Test | `YosysTestSuite/arch/xilinx/xilinx_srl` | YosysTestSuite/arch/xilinx/xilinx_srl |  |  |
| Test | `YosysTestSuite/asicworld/code_hdl_models_arbiter_tb` | YosysTestSuite/asicworld/code_hdl_models_arbiter_tb |  |  |
| Test | `YosysTestSuite/asicworld/code_verilog_tutorial_counter_tb` | YosysTestSuite/asicworld/code_verilog_tutorial_counter_tb |  |  |
| Test | `YosysTestSuite/asicworld/code_verilog_tutorial_first_counter_tb` | YosysTestSuite/asicworld/code_verilog_tutorial_first_counter_tb |  |  |
| Test | `YosysTestSuite/asicworld/code_verilog_tutorial_fsm_full_tb` | YosysTestSuite/asicworld/code_verilog_tutorial_fsm_full_tb |  |  |
| Test | `YosysTestSuite/errors/syntax_err01` | YosysTestSuite/errors/syntax_err01 |  |  |
| Test | `YosysTestSuite/errors/syntax_err02` | YosysTestSuite/errors/syntax_err02 |  |  |
| Test | `YosysTestSuite/errors/syntax_err03` | YosysTestSuite/errors/syntax_err03 |  |  |
| Test | `YosysTestSuite/errors/syntax_err04` | YosysTestSuite/errors/syntax_err04 |  |  |
| Test | `YosysTestSuite/errors/syntax_err05` | YosysTestSuite/errors/syntax_err05 |  |  |
| Test | `YosysTestSuite/errors/syntax_err07` | YosysTestSuite/errors/syntax_err07 |  |  |
| Test | `YosysTestSuite/errors/syntax_err08` | YosysTestSuite/errors/syntax_err08 |  |  |
| Test | `YosysTestSuite/errors/syntax_err10` | YosysTestSuite/errors/syntax_err10 |  |  |
| Test | `YosysTestSuite/errors/syntax_err11` | YosysTestSuite/errors/syntax_err11 |  |  |
| Test | `YosysTestSuite/lut/map_and` | YosysTestSuite/lut/map_and |  |  |
| Test | `YosysTestSuite/lut/map_cmp` | YosysTestSuite/lut/map_cmp |  |  |
| Test | `YosysTestSuite/lut/map_mux` | YosysTestSuite/lut/map_mux |  |  |
| Test | `YosysTestSuite/lut/map_not` | YosysTestSuite/lut/map_not |  |  |
| Test | `YosysTestSuite/lut/map_or` | YosysTestSuite/lut/map_or |  |  |
| Test | `YosysTestSuite/lut/map_xor` | YosysTestSuite/lut/map_xor |  |  |
| Test | `YosysTestSuite/opt/opt_expr_cmp` | YosysTestSuite/opt/opt_expr_cmp |  |  |
| Test | `YosysTestSuite/opt/opt_share_add_sub` | YosysTestSuite/opt/opt_share_add_sub |  |  |
| Test | `YosysTestSuite/opt/opt_share_cat` | YosysTestSuite/opt/opt_share_cat |  |  |
| Test | `YosysTestSuite/opt/opt_share_cat_multiuser` | YosysTestSuite/opt/opt_share_cat_multiuser |  |  |
| Test | `YosysTestSuite/rpc/design` | YosysTestSuite/rpc/design |  |  |
| Test | `YosysTestSuite/svinterfaces/svinterface_at_top_wrapper` | YosysTestSuite/svinterfaces/svinterface_at_top_wrapper |  |  |
| Test | `YosysTestSuite/svtypes/typedef_memory` | YosysTestSuite/svtypes/typedef_memory |  |  |
| Test | `YosysTestSuite/svtypes/typedef_memory_2` | YosysTestSuite/svtypes/typedef_memory_2 |  |  |
| Test | `YosysTestSuite/svtypes/typedef_package` | YosysTestSuite/svtypes/typedef_package |  |  |
| Test | `YosysTestSuite/svtypes/typedef_param` | YosysTestSuite/svtypes/typedef_param |  |  |
| Test | `YosysTestSuite/svtypes/typedef_scopes` | YosysTestSuite/svtypes/typedef_scopes |  |  |
| Test | `YosysTestSuite/svtypes/typedef_simple` | YosysTestSuite/svtypes/typedef_simple |  |  |
| Test | `YosysTestSuite/various/constmsk_testmap` | YosysTestSuite/various/constmsk_testmap |  |  |
| Test | `YosysTestSuite/various/shregmap` | YosysTestSuite/various/shregmap |  |  |
| Test | `YosysTests/architecture/synth_xilinx_srl/synth_xilinx_srl` | YosysTests/architecture/synth_xilinx_srl/synth_xilinx_srl |  |  |
| Test | `YosysTests/backends/write_aiger/write_aiger` | YosysTests/backends/write_aiger/write_aiger |  |  |
| Test | `YosysTests/backends/write_aiger_error/write_aiger_error` | YosysTests/backends/write_aiger_error/write_aiger_error |  |  |
| Test | `YosysTests/backends/write_blif/write_blif` | YosysTests/backends/write_blif/write_blif |  |  |
| Test | `YosysTests/backends/write_blif_error/write_blif_error` | YosysTests/backends/write_blif_error/write_blif_error |  |  |
| Test | `YosysTests/backends/write_btor/write_btor` | YosysTests/backends/write_btor/write_btor |  |  |
| Test | `YosysTests/backends/write_btor_init_assert/write_btor_init_assert` | YosysTests/backends/write_btor_init_assert/write_btor_init_assert |  |  |
| Test | `YosysTests/backends/write_btor_logic/write_btor_logic` | YosysTests/backends/write_btor_logic/write_btor_logic |  |  |
| Test | `YosysTests/backends/write_firrtl_logic/write_firrtl_logic` | YosysTests/backends/write_firrtl_logic/write_firrtl_logic |  |  |
| Test | `YosysTests/backends/write_firrtl_reduce/write_firrtl_reduce` | YosysTests/backends/write_firrtl_reduce/write_firrtl_reduce |  |  |
| Test | `YosysTests/backends/write_intersynth_error/write_intersynth_error` | YosysTests/backends/write_intersynth_error/write_intersynth_error |  |  |
| Test | `YosysTests/backends/write_smt2_init_assert/write_smt2_init_assert` | YosysTests/backends/write_smt2_init_assert/write_smt2_init_assert |  |  |
| Test | `YosysTests/backends/write_smt2_reduce/write_smt2_reduce` | YosysTests/backends/write_smt2_reduce/write_smt2_reduce |  |  |
| Test | `YosysTests/backends/write_smv_reduce/write_smv_reduce` | YosysTests/backends/write_smv_reduce/write_smv_reduce |  |  |
| Test | `YosysTests/backends/write_xaiger/write_xaiger` | YosysTests/backends/write_xaiger/write_xaiger |  |  |
| Test | `YosysTests/backends/write_xaiger_error/write_xaiger_error` | YosysTests/backends/write_xaiger_error/write_xaiger_error |  |  |
| Test | `YosysTests/equiv/equiv_opt/equiv_opt` | YosysTests/equiv/equiv_opt/equiv_opt |  |  |
| Test | `YosysTests/equiv/equiv_opt_error/equiv_opt_error` | YosysTests/equiv/equiv_opt_error/equiv_opt_error |  |  |
| Test | `YosysTests/frontends/read_aiger/read_aiger` | YosysTests/frontends/read_aiger/read_aiger |  |  |
| Test | `YosysTests/frontends/read_blif/read_blif` | YosysTests/frontends/read_blif/read_blif |  |  |
| Test | `YosysTests/frontends/read_blif_logic/read_blif_logic` | YosysTests/frontends/read_blif_logic/read_blif_logic |  |  |
| Test | `YosysTests/frontends/read_liberty_arith/read_liberty_arith` | YosysTests/frontends/read_liberty_arith/read_liberty_arith |  |  |
| Test | `YosysTests/frontends/read_verilog_assert/read_verilog_assert` | YosysTests/frontends/read_verilog_assert/read_verilog_assert |  |  |
| Test | `YosysTests/frontends/read_verilog_logic/read_verilog_logic` | YosysTests/frontends/read_verilog_logic/read_verilog_logic |  |  |
| Test | `YosysTests/frontends/verilog_lexer_assert_assume_restrict/verilog_lexer_assert_assume_restrict` | YosysTests/frontends/verilog_lexer_assert_assume_restrict/verilog_lexer_assert_assume_restrict |  |  |
| Test | `YosysTests/frontends/verilog_lexer_enum_typedef/verilog_lexer_enum_typedef` | YosysTests/frontends/verilog_lexer_enum_typedef/verilog_lexer_enum_typedef |  |  |
| Test | `YosysTests/frontends/verilog_lexer_package/verilog_lexer_package` | YosysTests/frontends/verilog_lexer_package/verilog_lexer_package |  |  |
| Test | `YosysTests/frontends/verilog_lexer_supply/verilog_lexer_supply` | YosysTests/frontends/verilog_lexer_supply/verilog_lexer_supply |  |  |
| Test | `YosysTests/misc/chformal/top` | YosysTests/misc/chformal/top |  |  |
| Test | `YosysTests/misc/chformal_error/top` | YosysTests/misc/chformal_error/top |  |  |
| Test | `YosysTests/misc/fmcombine_assert_assume/top` | YosysTests/misc/fmcombine_assert_assume/top |  |  |
| Test | `YosysTests/misc/miter_assert_assume/top` | YosysTests/misc/miter_assert_assume/top |  |  |
| Test | `YosysTests/misc/splitnets_logic/top` | YosysTests/misc/splitnets_logic/top |  |  |
| Test | `YosysTests/regression/issue_00081/issue_00081` | YosysTests/regression/issue_00081/issue_00081 |  |  |
| Test | `YosysTests/regression/issue_00082/issue_00082` | YosysTests/regression/issue_00082/issue_00082 |  |  |
| Test | `YosysTests/regression/issue_00085/issue_00085` | YosysTests/regression/issue_00085/issue_00085 |  |  |
| Test | `YosysTests/regression/issue_00086/issue_00086` | YosysTests/regression/issue_00086/issue_00086 |  |  |
| Test | `YosysTests/regression/issue_00089/issue_00089` | YosysTests/regression/issue_00089/issue_00089 |  |  |
| Test | `YosysTests/regression/issue_00093/issue_00093` | YosysTests/regression/issue_00093/issue_00093 |  |  |
| Test | `YosysTests/regression/issue_00095/issue_00095` | YosysTests/regression/issue_00095/issue_00095 |  |  |
| Test | `YosysTests/regression/issue_00096/issue_00096` | YosysTests/regression/issue_00096/issue_00096 |  |  |
| Test | `YosysTests/regression/issue_00349/issue_00349` | YosysTests/regression/issue_00349/issue_00349 |  |  |
| Test | `YosysTests/regression/issue_00502/issue_00502` | YosysTests/regression/issue_00502/issue_00502 |  |  |
| Test | `YosysTests/regression/issue_00524/issue_00524` | YosysTests/regression/issue_00524/issue_00524 |  |  |
| Test | `YosysTests/regression/issue_00589/issue_00589` | YosysTests/regression/issue_00589/issue_00589 |  |  |
| Test | `YosysTests/regression/issue_00635/issue_00635` | YosysTests/regression/issue_00635/issue_00635 |  |  |
| Test | `YosysTests/regression/issue_00807/issue_00807` | YosysTests/regression/issue_00807/issue_00807 |  |  |
| Test | `YosysTests/regression/issue_01131/issue_01131` | YosysTests/regression/issue_01131/issue_01131 |  |  |
| Test | `YosysTests/simple/opt_demorgan_reduce/opt_demorgan_reduce` | YosysTests/simple/opt_demorgan_reduce/opt_demorgan_reduce |  |  |
| Test | `YosysTests/simple/opt_merge_reduce/opt_merge_reduce` | YosysTests/simple/opt_merge_reduce/opt_merge_reduce |  |  |
| Test | `Zachjs/basic/flatten_sv` | Zachjs/basic/flatten_sv |  |  |
| Test | `Zachjs/basic/flatten_v` | Zachjs/basic/flatten_v |  |  |
| Test | `Zachjs/lex/macro_iv_sv` | Zachjs/lex/macro_iv_sv |  |  |
| Test | `Zachjs/lex/macro_iv_v` | Zachjs/lex/macro_iv_v |  |  |
| Test | `Zachjs/lex/macro_sv` | Zachjs/lex/macro_sv |  |  |
| Test | `Zachjs/lex/macro_whitespace_sv` | Zachjs/lex/macro_whitespace_sv |  |  |
| Test | `Zachjs/lex/macro_whitespace_v` | Zachjs/lex/macro_whitespace_v |  |  |
| Test | `Zachjs/lib/tb_dumper_v` | Zachjs/lib/tb_dumper_v |  |  |
| Test | `Zachjs/resolve/module_sv` | Zachjs/resolve/module_sv |  |  |
| Test | `Zachjs/resolve/reference_v` | Zachjs/resolve/reference_v |  |  |

</details>

### HLDB coverage

How much of each test's source code is represented in the HLDB design, averaged over all tests.

| | Value |
|---|---:|
| **Average HLDB coverage** | **98.4%** |
| Tests measured | 6,245 |

<details><summary><b>Not checked, per cpp</b></summary>

Events of each test's own files that its test_*.cpp has no `findEvent()` check for.

<details><summary><code>test_Attributes2.cpp</code> (Attributes2/Attributes2) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:241:34 | out_val |

</details>

<details><summary><code>test_CrossFileDefinitionsFileUnit.cpp</code> (CrossFile/CrossFileDefinitionsFileUnit) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | definitions.sv:35:9 | prg |

</details>

<details><summary><code>test_CrossFileDefinitionsNoFileUnit.cpp</code> (CrossFile/CrossFileDefinitionsNoFileUnit) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | definitions.sv:35:9 | prg |

</details>

<details><summary><code>test_DefParamIndex.cpp</code> (DefParamIndex/DefParamIndex) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `StandaloneGenerateBlock` [CP3111] | dut.sv:5:12 | foo |

</details>

<details><summary><code>test_Encoding_Utf16Source.cpp</code> (Encoding/Utf16Source) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | utf16_source.sv:1:19 | o |

</details>

<details><summary><code>test_11_error_rules.cpp</code> (ErrorCatalog/chapter-11/11--error_rules) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | 11--error_rules.sv:115:7 | f |

</details>

<details><summary><code>test_13_error_rules.cpp</code> (ErrorCatalog/chapter-13/13--error_rules) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `NotAConstantExpression` [CP3321] | 13--error_rules.sv:46:24 | junk |

</details>

<details><summary><code>test_18_error_rules.cpp</code> (ErrorCatalog/chapter-18/18--error_rules) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultiplyDefinedVariable` [CP3088] | 18--error_rules.sv:105:52 | r637_A |

</details>

<details><summary><code>test_6_error_rules.cpp</code> (ErrorCatalog/chapter-6/6--error_rules) -- 11 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:347:13 | r12b_byte |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:348:17 | r12b_shortint |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:349:12 | r12b_int |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:350:16 | r12b_longint |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:351:17 | r12b_realtime |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:352:15 | r12b_string |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:353:18 | r12b_p2 |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:354:20 | r12b_ubad |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:355:20 | r12b_eint |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:356:19 | r12b_tint |
| ERR | `IllegalNetDataType` [CP3250] | 6--error_rules.sv:357:12 | r12b_aint |

</details>

<details><summary><code>test_ExtendClassMember.cpp</code> (ExtendClassMember/ExtendClassMember) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `TooManyParameterOverrides` [CP3160] | dut.sv:9:90 | uvm_tlm_fifo |
| ERR | `UndefinedVariable` [CP3030] | dut.sv:9:90 | RSP |

</details>

<details><summary><code>test_FilePackUnion.cpp</code> (FilePackUnion/FilePackUnion) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `PackageRefersToUnitItem` [CP3126] | dut.sv:31:3 | padded_fooes_t |

</details>

<details><summary><code>test_illegal_sequence_property_local_variable.cpp</code> (Google/chapter-16/illegal_sequence_property_local_variable) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | 16.8--illegal-sequence-property-local-variable.sv:18:46 | data |

</details>

<details><summary><code>test_inherited_direction.cpp</code> (Google/chapter-23/inherited_direction) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | 23.2.2.3--inherited-direction.sv:18:29 | data |

</details>

<details><summary><code>test_24.3--program.cpp</code> (Google/chapter-24/24.3--program) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program.sv:16:9 | prog |

</details>

<details><summary><code>test_24.3--program_ansi_ports.cpp</code> (Google/chapter-24/24.3--program_ansi_ports) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_ansi_ports.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_attribute.cpp</code> (Google/chapter-24/24.3--program_attribute) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_attribute.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_class_declaration.cpp</code> (Google/chapter-24/24.3--program_class_declaration) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_class_declaration.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_clocking_block.cpp</code> (Google/chapter-24/24.3--program_clocking_block) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_clocking_block.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_concurrent_assertion.cpp</code> (Google/chapter-24/24.3--program_concurrent_assertion) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_concurrent_assertion.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_data_declarations.cpp</code> (Google/chapter-24/24.3--program_data_declarations) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_data_declarations.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_elab_severity_task.cpp</code> (Google/chapter-24/24.3--program_elab_severity_task) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_elab_severity_task.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_empty_port_list.cpp</code> (Google/chapter-24/24.3--program_empty_port_list) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_empty_port_list.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_end_label.cpp</code> (Google/chapter-24/24.3--program_end_label) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_end_label.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_err_always.cpp</code> (Google/chapter-24/24.3--program_err_always) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_always.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_always_comb.cpp</code> (Google/chapter-24/24.3--program_err_always_comb) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_always_comb.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_always_ff.cpp</code> (Google/chapter-24/24.3--program_err_always_ff) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_always_ff.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_always_latch.cpp</code> (Google/chapter-24/24.3--program_err_always_latch) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_always_latch.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_end_label_mismatch.cpp</code> (Google/chapter-24/24.3--program_err_end_label_mismatch) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_end_label_mismatch.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_gate_primitive.cpp</code> (Google/chapter-24/24.3--program_err_gate_primitive) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_gate_primitive.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_generate_always.cpp</code> (Google/chapter-24/24.3--program_err_generate_always) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_generate_always.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_generate_module_instance.cpp</code> (Google/chapter-24/24.3--program_err_generate_module_instance) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_generate_module_instance.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_err_import_without_ports.cpp</code> (Google/chapter-24/24.3--program_err_import_without_ports) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_import_without_ports.sv:28:9 | test |

</details>

<details><summary><code>test_24.3--program_err_interface_declaration.cpp</code> (Google/chapter-24/24.3--program_err_interface_declaration) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_interface_declaration.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_interface_instance.cpp</code> (Google/chapter-24/24.3--program_err_interface_instance) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_interface_instance.sv:28:9 | test |

</details>

<details><summary><code>test_24.3--program_err_module_declaration.cpp</code> (Google/chapter-24/24.3--program_err_module_declaration) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_module_declaration.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_module_instance.cpp</code> (Google/chapter-24/24.3--program_err_module_instance) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_module_instance.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_err_port_ref_from_module.cpp</code> (Google/chapter-24/24.3--program_err_port_ref_from_module) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_port_ref_from_module.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_program_declaration.cpp</code> (Google/chapter-24/24.3--program_err_program_declaration) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_program_declaration.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_program_instance.cpp</code> (Google/chapter-24/24.3--program_err_program_instance) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_program_instance.sv:24:9 | inner |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_program_instance.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_err_signal_ref_from_module.cpp</code> (Google/chapter-24/24.3--program_err_signal_ref_from_module) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_signal_ref_from_module.sv:25:11 | p |

</details>

<details><summary><code>test_24.3--program_err_specify_block.cpp</code> (Google/chapter-24/24.3--program_err_specify_block) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_specify_block.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_timeunit_mismatch.cpp</code> (Google/chapter-24/24.3--program_err_timeunit_mismatch) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_timeunit_mismatch.sv:24:9 | test |

</details>

<details><summary><code>test_24.3--program_err_udp_instance.cpp</code> (Google/chapter-24/24.3--program_err_udp_instance) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_err_udp_instance.sv:31:9 | test |

</details>

<details><summary><code>test_24.3--program_extern_ansi.cpp</code> (Google/chapter-24/24.3--program_extern_ansi) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_extern_ansi.sv:23:16 | test |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_extern_ansi.sv:25:9 | test |
| ERR | `UndefinedVariable` [CP3030] | 24.3--program_extern_ansi.sv:26:11 | b |
| ERR | `UndefinedVariable` [CP3030] | 24.3--program_extern_ansi.sv:26:15 | a |

</details>

<details><summary><code>test_24.3--program_extern_nonansi.cpp</code> (Google/chapter-24/24.3--program_extern_nonansi) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_extern_nonansi.sv:23:16 | test |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_extern_nonansi.sv:25:9 | test |

</details>

<details><summary><code>test_24.3--program_final.cpp</code> (Google/chapter-24/24.3--program_final) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_final.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_generate_if.cpp</code> (Google/chapter-24/24.3--program_generate_if) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_generate_if.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_generate_loop.cpp</code> (Google/chapter-24/24.3--program_generate_loop) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_generate_loop.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_generate_region.cpp</code> (Google/chapter-24/24.3--program_generate_region) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_generate_region.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_hier_ref_program_to_program.cpp</code> (Google/chapter-24/24.3--program_hier_ref_program_to_program) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_hier_ref_program_to_program.sv:24:11 | p1 |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_hier_ref_program_to_program.sv:28:11 | p2 |

</details>

<details><summary><code>test_24.3--program_instance_ordered.cpp</code> (Google/chapter-24/24.3--program_instance_ordered) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_instance_ordered.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_instance_wildcard.cpp</code> (Google/chapter-24/24.3--program_instance_wildcard) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_instance_wildcard.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_interface_port.cpp</code> (Google/chapter-24/24.3--program_interface_port) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_interface_port.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_lifetime_automatic.cpp</code> (Google/chapter-24/24.3--program_lifetime_automatic) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_lifetime_automatic.sv:23:19 | test |

</details>

<details><summary><code>test_24.3--program_lifetime_static.cpp</code> (Google/chapter-24/24.3--program_lifetime_static) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_lifetime_static.sv:23:16 | test |

</details>

<details><summary><code>test_24.3--program_modport_port.cpp</code> (Google/chapter-24/24.3--program_modport_port) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_modport_port.sv:29:9 | test |

</details>

<details><summary><code>test_24.3--program_multiple_initial.cpp</code> (Google/chapter-24/24.3--program_multiple_initial) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_multiple_initial.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_nested_in_interface.cpp</code> (Google/chapter-24/24.3--program_nested_in_interface) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_nested_in_interface.sv:25:11 | p |

</details>

<details><summary><code>test_24.3--program_nested_in_module.cpp</code> (Google/chapter-24/24.3--program_nested_in_module) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_nested_in_module.sv:25:11 | p1 |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_nested_in_module.sv:28:11 | p2 |

</details>

<details><summary><code>test_24.3--program_no_ports.cpp</code> (Google/chapter-24/24.3--program_no_ports) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_no_ports.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_nonansi_ports.cpp</code> (Google/chapter-24/24.3--program_nonansi_ports) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_nonansi_ports.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_nonblocking_assign.cpp</code> (Google/chapter-24/24.3--program_nonblocking_assign) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_nonblocking_assign.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_package_import_and_params.cpp</code> (Google/chapter-24/24.3--program_package_import_and_params) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_package_import_and_params.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_package_import_header.cpp</code> (Google/chapter-24/24.3--program_package_import_header) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_package_import_header.sv:27:9 | test |

</details>

<details><summary><code>test_24.3--program_parameter_port_list.cpp</code> (Google/chapter-24/24.3--program_parameter_port_list) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_parameter_port_list.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_reads_design_signal.cpp</code> (Google/chapter-24/24.3--program_reads_design_signal) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_reads_design_signal.sv:26:11 | p |

</details>

<details><summary><code>test_24.3--program_task_function.cpp</code> (Google/chapter-24/24.3--program_task_function) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_task_function.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_timeunits.cpp</code> (Google/chapter-24/24.3--program_timeunits) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_timeunits.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_timeunits_repeated.cpp</code> (Google/chapter-24/24.3--program_timeunits_repeated) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_timeunits_repeated.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_top_level_implicit.cpp</code> (Google/chapter-24/24.3--program_top_level_implicit) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_top_level_implicit.sv:23:9 | test |

</details>

<details><summary><code>test_24.3--program_two_instances.cpp</code> (Google/chapter-24/24.3--program_two_instances) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3--program_two_instances.sv:23:9 | test |

</details>

<details><summary><code>test_24.3.2--program_continuous_assign.cpp</code> (Google/chapter-24/24.3.2--program_continuous_assign) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.3.2--program_continuous_assign.sv:35:9 | p |

</details>

<details><summary><code>test_24.5--program_calls_module_function.cpp</code> (Google/chapter-24/24.5--program_calls_module_function) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_calls_module_function.sv:27:11 | p |

</details>

<details><summary><code>test_24.5--program_calls_module_task.cpp</code> (Google/chapter-24/24.5--program_calls_module_task) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_calls_module_task.sv:31:11 | p |

</details>

<details><summary><code>test_24.5--program_calls_other_program.cpp</code> (Google/chapter-24/24.5--program_calls_other_program) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_calls_other_program.sv:24:11 | p1 |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_calls_other_program.sv:29:11 | p2 |

</details>

<details><summary><code>test_24.5--program_err_module_calls_program_function.cpp</code> (Google/chapter-24/24.5--program_err_module_calls_program_function) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_err_module_calls_program_function.sv:25:11 | p |

</details>

<details><summary><code>test_24.5--program_err_module_calls_program_task.cpp</code> (Google/chapter-24/24.5--program_err_module_calls_program_task) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.5--program_err_module_calls_program_task.sv:25:11 | p |

</details>

<details><summary><code>test_24.6--anonymous_program_err_hier_ref.cpp</code> (Google/chapter-24/24.6--anonymous_program_err_hier_ref) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.6--anonymous_program_err_hier_ref.sv:24:9 | other |
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.6--anonymous_program_err_hier_ref.sv:52:9 | callee |

</details>

<details><summary><code>test_24.7--program_exit.cpp</code> (Google/chapter-24/24.7--program_exit) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.7--program_exit.sv:23:9 | test |

</details>

<details><summary><code>test_24.7--program_exit_from_task.cpp</code> (Google/chapter-24/24.7--program_exit_from_task) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | 24.7--program_exit_from_task.sv:23:9 | test |

</details>

<details><summary><code>test_26.4--pkg_header_import_conflict_err.cpp</code> (Google/chapter-26/26.4--pkg_header_import_conflict_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | 26.4--pkg_header_import_conflict_err.sv:28:34 | a |

</details>

<details><summary><code>test_26.6--pkg_export_assertion_items_unreferenced_err.cpp</code> (Google/chapter-26/26.6--pkg_export_assertion_items_unreferenced_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnresolvedProperty` [CP3042] | 26.6--pkg_export_assertion_items_unreferenced_err.sv:44:35 | pr |

</details>

<details><summary><code>test_28.10--pullup_two_terms_err.cpp</code> (Google/chapter-28/28.10--pullup_two_terms_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | 28.10--pullup_two_terms_err.sv:26:16 | n2 |

</details>

<details><summary><code>test_28.15.2--trireg_unknown_charge_err.cpp</code> (Google/chapter-28/28.15.2--trireg_unknown_charge_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | 28.15.2--trireg_unknown_charge_err.sv:25:11 | huge |

</details>

<details><summary><code>test_28.3.5--gate_array_no_name_err.cpp</code> (Google/chapter-28/28.3.5--gate_array_no_name_err) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | 28.3.5--gate_array_no_name_err.sv:26:17 | o |
| ERR | `DuplicateDeclaration` [CP3080] | 28.3.5--gate_array_no_name_err.sv:26:20 | a |
| ERR | `DuplicateDeclaration` [CP3080] | 28.3.5--gate_array_no_name_err.sv:26:23 | b |

</details>

<details><summary><code>test_28.8--tran_three_terms_err.cpp</code> (Google/chapter-28/28.8--tran_three_terms_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | 28.8--tran_three_terms_err.sv:26:20 | en |

</details>

<details><summary><code>test_5.6.4--compiler-directives-include.cpp</code> (Google/chapter-5/5.6.4--compiler-directives-include) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `CannotOpenIncludeFile` [PP1214] | 5.6.4--compiler-directives-include.sv:16:1 | /dev/null |

</details>

<details><summary><code>test_illegal_space_in_number.cpp</code> (Google/chapter-5/illegal_space_in_number) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | 5.7.1--illegal-space-in-number.sv:24:18 | h |
| ERR | `UnsupportedTypespec` [CP3032] | 5.7.1--illegal-space-in-number.sv:25:16 | s |

</details>

<details><summary><code>test_6.19.4_enum_assign_contexts_err.cpp</code> (Google/chapter-6/6.19.4--enum_assign_contexts_err) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | 6.19.4--enum_assign_contexts_err.sv:35:27 | i |

</details>

<details><summary><code>test_class_member_test_43.cpp</code> (Google/generic/member/class_member_test_43) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | class_member_test_43.sv:9:10 | M |
| ERR | `UndefinedVariable` [CP3030] | class_member_test_43.sv:9:12 | N |

</details>

<details><summary><code>test_class_member_test_47.cpp</code> (Google/generic/member/class_member_test_47) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | class_member_test_47.sv:11:26 | N |
| ERR | `UndefinedVariable` [CP3030] | class_member_test_47.sv:12:26 | N |

</details>

<details><summary><code>test_class_member_test_50.cpp</code> (Google/generic/member/class_member_test_50) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | class_member_test_50.sv:8:28 | J |
| ERR | `UndefinedVariable` [CP3030] | class_member_test_50.sv:8:30 | K |
| ERR | `UndefinedVariable` [CP3030] | class_member_test_50.sv:9:26 | N |

</details>

<details><summary><code>test_drive_strength.cpp</code> (Icarus/ivltests/drive_strength) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultipleContAssign` [CP3262] | drive_strength.v:54:29 | st1st0 |

</details>

<details><summary><code>test_signed7.cpp</code> (Icarus/ivltests/signed7) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | signed7.v:41:41 | val_ws |
| WRN | `SignedUnsignedPortConn` [CP3209] | signed7.v:49:45 | val_ws |

</details>

<details><summary><code>test_test_mos_strength_reduction.cpp</code> (Icarus/ivltests/test_mos_strength_reduction) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultipleContAssign` [CP3262] | test_mos_strength_reduction.v:131:27 | st1st0 |

</details>

<details><summary><code>test_IfElseGen.cpp</code> (IfElseGen/IfElseGen) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | dut.sv:12:3 | BAD1 |
| ERR | `UnsupportedTypespec` [CP3032] | dut.sv:20:3 | BAD2 |

</details>

<details><summary><code>test_IllegalArraySize.cpp</code> (IllegalArraySize/IllegalArraySize) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalZeroValue` [CP3277] | dut.sv:3:12 | 0 |
| ERR | `IllegalZeroValue` [CP3277] | dut.sv:9:10 | -1 |
| ERR | `IllegalZeroValue` [CP3277] | dut.sv:14:10 | 0 |

</details>

<details><summary><code>test_IndexedSelect.cpp</code> (IndexedSelect/IndexedSelect) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `ProgramObsoleteUsage` [CP3242] | dut.sv:32:9 | items_prog |

</details>

<details><summary><code>test_Instantiations.cpp</code> (Instantiations/Instantiations) -- 6 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:120:16 | out |
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:130:14 | out |
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:131:13 | out |
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:132:14 | out |
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:135:15 | a |
| ERR | `IllegalPrimitiveTerminal` [CP3213] | dut.sv:135:18 | b |

</details>

<details><summary><code>test_MultiPort.cpp</code> (MultiPort/MultiPort) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | dut.sv:9:25 | a |
| ERR | `IllegalNetDataType` [CP3250] | dut.sv:9:28 | b |

</details>

<details><summary><code>test_PortWildcard.cpp</code> (PortWildcard/PortWildcard) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `ImplicitPortConnectionUndeclared` [CP3202] | dut.sv:17:30 | rst_l |

</details>

<details><summary><code>test_SimpleIncludeAndMacros.cpp</code> (SimpleIncludeAndMacros/SimpleIncludeAndMacros) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPrimitiveTerminal` [CP3213] | lib.v:21:29 | Q |

</details>

<details><summary><code>test_UnitSimpleIncludeAndMacros.cpp</code> (SimpleIncludeAndMacros/UnitSimpleIncludeAndMacros) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPrimitiveTerminal` [CP3213] | lib.v:21:29 | Q |

</details>

<details><summary><code>test_sky130_fd_sc_hd__macro_sparecell.functional.cpp</code> (Sky130Cell/cells/cells/sky130_fd_sc_hd__macro_sparecell.functional) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPrimitiveTerminal` [CP3213] | cells/cells/sky130_fd_sc_hd__macro_sparecell.functional.v:66:38 | LO |

</details>

<details><summary><code>test_StaticElaboration.cpp</code> (StaticElaboration/StaticElaboration) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `PackageRefersToUnitItem` [CP3126] | dut.sv:185:11 | param_cls |
| ERR | `PackageRefersToUnitItem` [CP3126] | dut.sv:227:11 | param_cls |

</details>

<details><summary><code>test_VpiWalksScr1.cpp</code> (VpiWalks/VpiWalksScr1) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `UndefUnknownMacro` [PP1244] | src/includes/scr1_arch_description.svh:57:11 | SCR1_RVE_EXT |
| WRN | `UndefUnknownMacro` [PP1244] | src/includes/scr1_arch_description.svh:63:11 | SCR1_CLKCTRL_EN |

</details>

<details><summary><code>test_VpiWalksUVM.cpp</code> (VpiWalks/VpiWalksUVM) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalNetDataType` [CP3250] | design.sv:25:13 | clk |

</details>

<details><summary><code>test_test_parse2synthtrans.v.cpp</code> (Yosys/hana/test_parse2synthtrans.v) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultipleContAssign` [CP3262] | hana/test_parse2synthtrans.v:59:8 | out |
| ERR | `MultipleContAssign` [CP3262] | hana/test_parse2synthtrans.v:74:8 | out |
| ERR | `MultipleContAssign` [CP3262] | hana/test_parse2synthtrans.v:75:8 | out |
| ERR | `MultipleContAssign` [CP3262] | hana/test_parse2synthtrans.v:76:8 | out |

</details>

<details><summary><code>test_map_and.v.cpp</code> (Yosys/lut/map_and.v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | lut/map_and.v:4:16 | a |
| ERR | `UndefinedVariable` [CP3030] | lut/map_and.v:4:18 | b |

</details>

<details><summary><code>test_map_mux.v.cpp</code> (Yosys/lut/map_mux.v) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | lut/map_mux.v:4:16 | s |
| ERR | `UndefinedVariable` [CP3030] | lut/map_mux.v:4:18 | a |
| ERR | `UndefinedVariable` [CP3030] | lut/map_mux.v:4:20 | b |

</details>

<details><summary><code>test_map_not.v.cpp</code> (Yosys/lut/map_not.v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | lut/map_not.v:4:17 | a |

</details>

<details><summary><code>test_map_or.v.cpp</code> (Yosys/lut/map_or.v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | lut/map_or.v:4:16 | a |
| ERR | `UndefinedVariable` [CP3030] | lut/map_or.v:4:18 | b |

</details>

<details><summary><code>test_map_xor.v.cpp</code> (Yosys/lut/map_xor.v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | lut/map_xor.v:4:16 | a |
| ERR | `UndefinedVariable` [CP3030] | lut/map_xor.v:4:18 | b |

</details>

<details><summary><code>test_initval.v.cpp</code> (Yosys/sat/initval.v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | sat/initval.v:2:13 | foo |

</details>

<details><summary><code>test_hierarchy.v.cpp</code> (Yosys/simple/hierarchy.v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | simple/hierarchy.v:12:34 | b |

</details>

<details><summary><code>test_mem_arst.v.cpp</code> (Yosys/simple/mem_arst.v) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | simple/mem_arst.v:13:23 | Data_o |
| ERR | `IllegalWireLhs` [CP3342] | simple/mem_arst.v:26:7 | Data_o |
| ERR | `IllegalWireLhs` [CP3342] | simple/mem_arst.v:34:7 | Data_o |

</details>

<details><summary><code>test_memory.v.cpp</code> (Yosys/simple/memory.v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | simple/memory.v:141:33 | rst |
| ERR | `DuplicateDeclaration` [CP3080] | simple/memory.v:160:33 | rst |

</details>

<details><summary><code>test_recursive.v.cpp</code> (Yosys/techmap/recursive.v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | techmap/recursive.v:2:1 | sub |
| ERR | `UnsupportedTypespec` [CP3032] | techmap/recursive.v:7:1 | sub |

</details>

<details><summary><code>test_constmsk_testmap.v.cpp</code> (Yosys/various/constmsk_testmap.v) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | various/constmsk_testmap.v:41:13 | Y |
| ERR | `UndefinedVariable` [CP3030] | various/constmsk_testmap.v:45:28 | A |
| ERR | `UndefinedVariable` [CP3030] | various/constmsk_testmap.v:46:13 | Y |

</details>

<details><summary><code>test_pmux2shiftx.v.cpp</code> (Yosys/various/pmux2shiftx.v) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalWireLhs` [CP3342] | various/pmux2shiftx.v:39:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | various/pmux2shiftx.v:40:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | various/pmux2shiftx.v:41:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | various/pmux2shiftx.v:42:14 | o |

</details>

<details><summary><code>test_YosysBigSimOpenMsp.cpp</code> (YosysBigSim/openmsp430/YosysBigSimOpenMsp) -- 78 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:249:8 | PMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:250:8 | PMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:251:8 | DMEM_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:252:8 | DMEM_CUSTOM_SIZE |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:253:8 | PER_CUSTOM_AWIDTH |
| WRN | `UndefUnknownMacro` [PP1244] | rtl/openMSP430_undefines.v:254:8 | PER_CUSTOM_SIZE |

</details>

<details><summary><code>test_YosysBigSimPong.cpp</code> (YosysBigSim/verilog-pong/YosysBigSimPong) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `UndefUnknownMacro` [PP1244] | sim/bench.v:5:8 | WRITE_FRAMES_PPM |

</details>

<details><summary><code>test_YosysCam.cpp</code> (YosysCam/YosysCam) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultiplyDefinedDesignUnit` [CP3081] | priority_encoder.vh:32:1 | priority_encoder #(.WIDTH(4), .LSB_PRIORITY("LOW")) |

</details>

<details><summary><code>test_YosysDsp.cpp</code> (YosysDsp/YosysDsp) -- 5 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `CannotOpenIncludeFile` [PP1214] | fastfir_dynamictaps.v:20:1 | fastfir.vh |
| ERR | `CannotOpenIncludeFile` [PP1214] | fastfir_dynamictaps.v:21:1 | firtap.vh |
| ERR | `CannotOpenIncludeFile` [PP1214] | fastfir_fixedtaps.v:20:1 | fastfir.vh |
| ERR | `CannotOpenIncludeFile` [PP1214] | fastfir_fixedtaps.v:21:1 | firtap.vh |
| ERR | `CannotOpenIncludeFile` [PP1214] | slowfil_fixedtaps.v:21:1 | slowfil.vh |

</details>

<details><summary><code>test_YosysEth.cpp</code> (YosysEth/YosysEth) -- 20 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:317:1 | verilog-ethernet/rtl/udp_complete_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:318:1 | verilog-ethernet/rtl/udp_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:319:1 | verilog-ethernet/rtl/ip_complete_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:320:1 | verilog-ethernet/rtl/ip_arb_mux.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:321:1 | verilog-ethernet/rtl/../lib/axis/rtl/arbiter.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:322:1 | verilog-ethernet/rtl/arp_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:323:1 | verilog-ethernet/rtl/ip_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:324:1 | verilog-ethernet/rtl/eth_arb_mux.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:325:1 | verilog-ethernet/rtl/udp_checksum_gen_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:326:1 | verilog-ethernet/rtl/udp_ip_tx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:327:1 | verilog-ethernet/rtl/udp_ip_rx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:328:1 | verilog-ethernet/lib/axis/rtl/axis_fifo.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:329:1 | verilog-ethernet/rtl/ip_eth_tx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:330:1 | verilog-ethernet/rtl/ip_eth_rx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:331:1 | verilog-ethernet/rtl/arp_cache.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:332:1 | verilog-ethernet/rtl/arp_eth_tx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:333:1 | verilog-ethernet/rtl/arp_eth_rx_64.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:334:1 | verilog-ethernet/lib/axis/rtl/priority_encoder.v |
| ERR | `CannotOpenIncludeFile` [PP1214] | udp_complete_64_top.v:335:1 | verilog-ethernet/rtl/lfsr.v |
| ERR | `UnsupportedTypespec` [CP3032] | udp_complete_64_top.v:170:1 | udp_complete_64 |

</details>

<details><summary><code>test_YosysIce40.cpp</code> (YosysIce40/YosysIce40) -- 44 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `MacroUnusedArgument` [PP1242] | design01.v:417:11 | debug_command |
| WRN | `MacroUnusedArgument` [PP1242] | design01.v:429:11 | assert_expr |
| ERR | `DuplicateDeclaration` [CP3080] | design03.v:7822:6 | cart_ready |
| ERR | `UnsupportedTypespec` [CP3032] | design01.v:63:2 | SB_IO |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:39:3 | SB_RAM40_4K |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:73:15 | pins |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:84:7 | SB_IO |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:103:3 | SB_IO |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:116:3 | SB_IO |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:717:3 | SB_LUT4 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:132:18 | PIO1_02 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:133:18 | PIO1_03 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:134:18 | PIO1_04 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:135:18 | PIO1_05 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:136:18 | PIO1_06 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:137:18 | PIO1_07 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:138:18 | PIO1_08 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:139:18 | PIO1_09 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:141:18 | PIO0_02 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:142:18 | PIO0_03 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:143:18 | PIO0_04 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:144:18 | PIO0_05 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:145:18 | PIO0_06 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:146:18 | PIO0_07 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:147:18 | PIO0_08 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:148:18 | PIO0_09 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:150:18 | PIO2_10 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:151:18 | PIO2_11 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:152:18 | PIO2_12 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:153:18 | PIO2_13 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:154:18 | PIO2_14 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:155:18 | PIO2_15 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:156:18 | PIO2_16 |
| ERR | `IllegalVariableOnInoutPort` [CP3204] | design02.v:157:18 | PIO2_17 |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:168:3 | SB_PLL40_CORE |
| ERR | `UnsupportedTypespec` [CP3032] | design02.v:758:3 | SB_WARMBOOT |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:23:1 | SB_SPRAM256KA |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:37:1 | SB_SPRAM256KA |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:52:1 | SB_SPRAM256KA |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:66:1 | SB_SPRAM256KA |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:134:1 | SB_PLL40_CORE |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:5030:1 | SB_IO |
| ERR | `UnsupportedTypespec` [CP3032] | design03.v:5119:3 | SB_GB |
| ERR | `UndefinedVariable` [CP3030] | design03.v:7314:16 | mmc5_chr_dout |

</details>

<details><summary><code>test_synth_greenpak4_wide_ffs.cpp</code> (YosysTests/architecture/synth_greenpak4_wide_ffs/synth_greenpak4_wide_ffs) -- 10 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:22:5 | GP_DFF |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:24:5 | GP_INV |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:33:5 | GP_DFFR |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:35:5 | GP_INV |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:44:5 | GP_DFFS |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:46:5 | GP_INV |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:55:5 | GP_DFFSI |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:57:5 | GP_INV |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:66:5 | GP_DLATCHS |
| ERR | `UnsupportedTypespec` [CP3032] | synth_greenpak4_wide_ffs/top.v:68:5 | GP_INV |

</details>

<details><summary><code>test_synth_ice40_mem.cpp</code> (YosysTests/architecture/synth_ice40_mem/synth_ice40_mem) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | synth_ice40_mem/top.v:24:2 | SB_RAM40_4K |
| ERR | `UnsupportedTypespec` [CP3032] | synth_ice40_mem/top.v:42:4 | SB_RAM40_4K |

</details>

<details><summary><code>test_synth_xilinx_dsp.cpp</code> (YosysTests/architecture/synth_xilinx_dsp/synth_xilinx_dsp) -- 6 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultiplyDefinedDesignUnit` [CP3081] | synth_xilinx_dsp/mul_25s_18s_keepABP_.v:25:1 | __test |
| ERR | `MultiplyDefinedDesignUnit` [CP3081] | synth_xilinx_dsp/mul_32_32_keepB_.v:25:1 | __test |
| ERR | `MultiplyDefinedDesignUnit` [CP3081] | synth_xilinx_dsp/ug901a.v:45:1 | __test |
| ERR | `MultiplyDefinedDesignUnit` [CP3081] | synth_xilinx_dsp/ug901b.v:102:1 | __test |
| WRN | `SignedUnsignedPortConn` [CP3209] | synth_xilinx_dsp/ug901b.v:27:2 | datain |
| WRN | `SignedUnsignedPortConn` [CP3209] | synth_xilinx_dsp/ug901b.v:28:2 | shifterout |

</details>

<details><summary><code>test_xilinx_srl.cpp</code> (YosysTests/architecture/xilinx_srl/xilinx_srl) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | xilinx_srl/testbench.v:22:15 | clk |
| WRN | `SignedUnsignedPortConn` [CP3209] | xilinx_srl/testbench.v:23:15 | in |

</details>

<details><summary><code>test_write_btor_shiftx.cpp</code> (YosysTests/backends/write_btor_shiftx/write_btor_shiftx) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | write_btor_shiftx/testbench.v:19:2 | in |
| WRN | `SignedUnsignedPortConn` [CP3209] | write_btor_shiftx/testbench.v:20:2 | out |

</details>

<details><summary><code>test_write_firrtl_error.cpp</code> (YosysTests/backends/write_firrtl_error/write_firrtl_error) -- 6 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:12:9 | q_a |
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:13:9 | q_b |
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:26:4 | q_a |
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:30:4 | q_a |
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:44:4 | q_b |
| ERR | `IllegalWireLhs` [CP3342] | write_firrtl_error/top2.v:48:4 | q_b |

</details>

<details><summary><code>test_write_firrtl_shift.cpp</code> (YosysTests/backends/write_firrtl_shift/write_firrtl_shift) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | write_firrtl_shift/testbench.v:25:2 | out |
| WRN | `SignedUnsignedPortConn` [CP3209] | write_firrtl_shift/testbench.v:26:2 | carryout |

</details>

<details><summary><code>test_write_firrtl_shiftx.cpp</code> (YosysTests/backends/write_firrtl_shiftx/write_firrtl_shiftx) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | write_firrtl_shiftx/testbench.v:19:2 | in |
| WRN | `SignedUnsignedPortConn` [CP3209] | write_firrtl_shiftx/testbench.v:20:2 | out |

</details>

<details><summary><code>test_write_smt2_shiftx.cpp</code> (YosysTests/backends/write_smt2_shiftx/write_smt2_shiftx) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | write_smt2_shiftx/testbench.v:19:2 | in |
| WRN | `SignedUnsignedPortConn` [CP3209] | write_smt2_shiftx/testbench.v:20:2 | out |

</details>

<details><summary><code>test_ecp5_rom.cpp</code> (YosysTestSuite/arch/ecp5/rom) -- 7 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalWireLhs` [CP3342] | rom.v:9:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:10:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:11:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:12:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:13:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:14:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:15:11 | data |

</details>

<details><summary><code>test_ice40_rom.cpp</code> (YosysTestSuite/arch/ice40/rom) -- 7 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalWireLhs` [CP3342] | rom.v:9:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:10:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:11:5 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:12:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:13:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:14:6 | data |
| ERR | `IllegalWireLhs` [CP3342] | rom.v:15:11 | data |

</details>

<details><summary><code>test_test_parse2synthtrans.cpp</code> (YosysTestSuite/hana/test_parse2synthtrans) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `MultipleContAssign` [CP3262] | test_parse2synthtrans.v:59:8 | out |
| ERR | `MultipleContAssign` [CP3262] | test_parse2synthtrans.v:74:8 | out |
| ERR | `MultipleContAssign` [CP3262] | test_parse2synthtrans.v:75:8 | out |
| ERR | `MultipleContAssign` [CP3262] | test_parse2synthtrans.v:76:8 | out |

</details>

<details><summary><code>test_initval.cpp</code> (YosysTestSuite/sat/initval) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalPortRedeclaration` [CP3186] | initval.v:2:13 | foo |
| ERR | `IllegalPortRedeclaration` [CP3186] | initval.v:4:13 | asdf |
| ERR | `DuplicateDeclaration` [CP3080] | initval.v:2:13 | foo |
| ERR | `DuplicateDeclaration` [CP3080] | initval.v:4:13 | asdf |

</details>

<details><summary><code>test_hierarchy.cpp</code> (YosysTestSuite/simple/hierarchy) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `SignedUnsignedPortConn` [CP3209] | hierarchy.v:12:34 | b |

</details>

<details><summary><code>test_mem_arst.cpp</code> (YosysTestSuite/simple/mem_arst) -- 3 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | mem_arst.v:13:23 | Data_o |
| ERR | `IllegalWireLhs` [CP3342] | mem_arst.v:26:7 | Data_o |
| ERR | `IllegalWireLhs` [CP3342] | mem_arst.v:34:7 | Data_o |

</details>

<details><summary><code>test_memory.cpp</code> (YosysTestSuite/simple/memory) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `DuplicateDeclaration` [CP3080] | memory.v:141:33 | rst |
| ERR | `DuplicateDeclaration` [CP3080] | memory.v:160:33 | rst |

</details>

<details><summary><code>test_recursive.cpp</code> (YosysTestSuite/techmap/recursive) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | recursive.v:2:1 | sub |
| ERR | `UnsupportedTypespec` [CP3032] | recursive.v:7:1 | sub |

</details>

<details><summary><code>test_abc9.cpp</code> (YosysTestSuite/various/abc9) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | abc9.v:9:1 | unknown |
| ERR | `UnsupportedTypespec` [CP3032] | abc9.v:10:1 | unknown2 |

</details>

<details><summary><code>test_pmux2shiftx.cpp</code> (YosysTestSuite/various/pmux2shiftx) -- 4 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `IllegalWireLhs` [CP3342] | pmux2shiftx.v:39:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | pmux2shiftx.v:40:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | pmux2shiftx.v:41:8 | o |
| ERR | `IllegalWireLhs` [CP3342] | pmux2shiftx.v:42:14 | o |

</details>

<details><summary><code>test_flatten_tb_v.cpp</code> (Zachjs/basic/flatten_tb_v) -- 2 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UndefinedVariable` [CP3030] | basic/flatten.sv:9:42 | a |
| ERR | `UndefinedVariable` [CP3030] | basic/flatten.sv:9:47 | b |

</details>

<details><summary><code>test_cond_sv.cpp</code> (Zachjs/lex/cond_sv) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `UndefUnknownMacro` [PP1244] | lex/cond.vh:1:8 | RESULT |

</details>

<details><summary><code>test_cond_v.cpp</code> (Zachjs/lex/cond_v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `UndefUnknownMacro` [PP1244] | lex/cond.vh:1:8 | RESULT |

</details>

<details><summary><code>test_empty_v.cpp</code> (Zachjs/lib/empty_v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| WRN | `InvalidAstNodeLocation` [DV4803] |  |  |

</details>

<details><summary><code>test_array_tb_v.cpp</code> (Zachjs/relong/array_tb_v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | relong/array.sv:12:13 | DoesNotExit |

</details>

<details><summary><code>test_cache_request_sv.cpp</code> (Zachjs/relong/cache_request_sv) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | relong/cache_request.sv:42:13 | BadTypeLayout |

</details>

<details><summary><code>test_cache_request_tb_v.cpp</code> (Zachjs/relong/cache_request_tb_v) -- 1 not checked</summary>

| | Code | Location | Symbol |
|---|---|---|---|
| ERR | `UnsupportedTypespec` [CP3032] | relong/cache_request.sv:42:13 | BadTypeLayout |

</details>

</details>

Full per-test and per-code detail: `report.xlsx` in the run's Summary artifact.

