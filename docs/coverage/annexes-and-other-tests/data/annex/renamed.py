# Productions whose use shows in the tree under another name. Each entry: production -> nodes, or parent>child
# pairs, that only appear when the production was used. "#x" are literal forms found in the tokens' text
# (scan_logs.py). Productions of the standard that only name an identifier in one role are mapped to the
# identifier's place in the tree.
def pairs(parents, kids):
    return ['%s>%s' % (p, k) for p in parents.split() for k in kids.split()]


NETS = 'SUPPLY0 SUPPLY1 TRI TRIAND TRIOR TRIREG TRI0 TRI1 UWIRE WIRE WAND WOR'
ID = 'SIMPLE_IDENTIFIER ESCAPED_IDENTIFIER'
RENAMED = {
    # A.1
    'timeunits_declaration': ['TimeUnitsDecl_TimeUnitTimePrecision', 'TimeUnitsDecl_TimeUnit', 'TimeUnitsDecl_TimeUnitDiv',
                              'TimeUnitsDecl_TimePrecision', 'TimeUnitsDecl_TimePrecisionTimeUnit'],
    'list_of_port_declarations': ['Port_declaration_list'],
    'elaboration_severity_system_task': ['Elaboration_system_task'],
    'severity_system_task': ['Elaboration_system_task'],
    'finish_number': ['$fatal>INTEGRAL_NUMBER'],                 # finish_number.py
    'bind_target_scope': pairs('Bind_directive', ID),
    'default_clause': ['Config_rule_statement>DEFAULT'],
    'checker_port_direction': pairs('Checker_port_item', 'INPUT OUTPUT'),
    'class_constructor_arg_list': pairs('Class_constructor_declaration Class_constructor_prototype', 'Tf_port_item_list'),
    'class_constructor_arg': pairs('Class_constructor_declaration Class_constructor_prototype', 'Tf_port_item_list'),
    'class_item_qualifier': pairs('Class_property Class_method', 'STATIC PROTECTED LOCAL'),
    'property_qualifier': pairs('Class_property', 'STATIC PROTECTED LOCAL RAND RANDC'),
    'random_qualifier': pairs('Class_property Struct_union_member', 'RAND RANDC'),
    'method_qualifier': pairs('Class_method', 'VIRTUAL PURE STATIC PROTECTED LOCAL'),
    'dist_weight': ['DistWeight_AssignValue', 'DistWeight_AssignRange'],
    'constraint_prototype_qualifier': pairs('Constraint_prototype', 'EXTERN PURE'),
    # A.2
    'type_parameter_declaration': pairs('Parameter_declaration Local_parameter_declaration', 'TYPE'),
    'forward_type': pairs('Type_declaration', 'ENUM STRUCT UNION CLASS Interface_class_keyword'),
    'lifetime': pairs('Function_declaration Task_declaration Data_declaration Program_ansi_header Program_nonansi_header '
                      'Interface_ansi_header Interface_nonansi_header Module_ansi_header Module_nonansi_header '
                      'Package_declaration Class_declaration', 'STATIC AUTOMATIC'),
    'integer_atom_type': 'BYTE SHORTINT INT LONGINT INTEGER TIME'.split(),
    'integer_vector_type': 'BIT LOGIC REG'.split(),
    'non_integer_type': 'SHORTREAL REAL REALTIME'.split(),
    'net_type': pairs('Net_declaration Net_port_type', NETS),
    'signing': ['SIGNED', 'UNSIGNED'],
    'data_type_or_incomplete_class_scoped_type': ['Type_assignment>Data_type'],
    'delay_value': ['Pound_delay_value'],
    'list_of_net_decl_assignments': ['Net_decl_assignment_list'],
    'list_of_param_assignments': ['Param_assignment_list'],
    'list_of_type_assignments': ['Type_assignment_list'],
    'list_of_variable_identifiers': ['Variable_identifier_list'],
    'list_of_variable_port_identifiers': ['Variable_port_identifier_list'],
    'dpi_function_import_property': pairs('Dpi_import_export', 'CONTEXT PURE'),
    'dpi_function_proto': ['Dpi_import_export>Function_prototype'],
    'dpi_task_proto': ['Dpi_import_export>Task_prototype'],
    'tf_port_list': ['Tf_port_item_list'],
    'modport_declaration': ['Modport_item'],
    'property_list_of_arguments': ['Property_instance>Actual_arg_list'],
    'sequence_list_of_arguments': ['Sequence_instance>Sequence_argument_list'],
    'sequence_abbrev': ['Sequence_expr>Consecutive_repetition'],
    'nonconsecutive_repetition': ['Non_consecutive_repetition'],
    'list_of_cross_items': ['Cross_item_list'],
    'covergroup_expression': ['Cover_point>Expression', 'Range_list'],
    # A.3
    'cmos_switchtype': pairs('Gate_instantiation', 'CMOS RCMOS'),
    'enable_gatetype': pairs('Gate_instantiation', 'BUFIF0 BUFIF1 NOTIF0 NOTIF1'),
    'mos_switchtype': pairs('Gate_instantiation', 'NMOS PMOS RNMOS RPMOS'),
    'n_input_gatetype': pairs('Gate_instantiation', 'AND NAND OR NOR XOR XNOR'),
    'n_output_gatetype': pairs('Gate_instantiation', 'BUF NOT'),
    'pass_en_switchtype': pairs('Gate_instantiation', 'TRANIF0 TRANIF1 RTRANIF1 RTRANIF0'),
    'pass_switchtype': pairs('Gate_instantiation', 'TRAN RTRAN'),
    # A.4
    'list_of_parameter_value_assignments': ['Parameter_assignment_list'],
    'list_of_port_connections': ['Port_connection_list'],
    'list_of_checker_port_connections': ['Checker_port_connection_list'],
    # A.6
    'list_of_net_assignments': ['Net_assignment_list'],
    'list_of_variable_assignments': ['Variable_assignment_list'],
    'unique_priority': pairs('Conditional_statement Case_statement', 'UNIQUE UNIQUE0 PRIORITY'),
    'cond_pattern': ['Expression_or_cond_pattern>MATCHES'],
    'case_keyword': pairs('Case_statement', 'CASE CASEZ CASEX'),
    'case_item_expression': ['Case_item>Expression'],
    'assignment_pattern_net_lvalue': ['Net_lvalue>Assignment_pattern'],
    'assignment_pattern_variable_lvalue': ['Variable_lvalue>Assignment_pattern'],
    'default_skew': ['DefaultSkew_InputOutput'],
    'clocking_direction': ['ClockingDir_Input', 'ClockingDir_Output', 'ClockingDir_InputOutput', 'ClockingDir_Inout'],
    'list_of_clocking_decl_assign': ['Clocking_decl_assign_list'],
    'cycle_delay': ['Pound_time_literal>POUND_POUND_DELAY', 'Cycle_delay'],
    'rs_production': ['Production'], 'rs_weight_specification': ['Rs_rule>Expression'],
    'rs_production_item': ['Production_item'],
    # A.7
    'parallel_path_description': ['Simple_path_declaration>TRANSITION_OP', 'Simple_path_declaration>PLUS_TRANSITION_OP',
                                  'Simple_path_declaration>MINUS_TRANSITION_OP'],
    'full_path_description': ['Simple_path_declaration>FULL_CONN_OP'],
    'data_source_expression': pairs('Parallel_edge_sensitive_path_description Full_edge_sensitive_path_description', 'Expression'),
    'edge_identifier': pairs('Parallel_edge_sensitive_path_description Full_edge_sensitive_path_description', 'POSEDGE NEGEDGE EDGE'),
    'polarity_operator': pairs('Simple_path_declaration Parallel_edge_sensitive_path_description Full_edge_sensitive_path_description',
                               'PLUS MINUS PLUS_TRANSITION_OP MINUS_TRANSITION_OP INC_PART_SELECT_OP DEC_PART_SELECT_OP'),
    '$setup_timing_check': ['Dollar_setup_timing_check'], '$hold_timing_check': ['Dollar_hold_timing_check'],
    '$setuphold_timing_check': ['Dollar_setuphold_timing_check'], '$recovery_timing_check': ['Dollar_recovery_timing_check'],
    '$removal_timing_check': ['Dollar_removal_timing_check'], '$recrem_timing_check': ['Dollar_recrem_timing_check'],
    '$skew_timing_check': ['Dollar_skew_timing_check'], '$timeskew_timing_check': ['Dollar_timeskew_timing_check'],
    '$fullskew_timing_check': ['Dollar_fullskew_timing_check'], '$period_timing_check': ['Dollar_period_timing_check'],
    '$width_timing_check': ['Dollar_width_timing_check'], '$nochange_timing_check': ['Dollar_nochange_timing_check'],
    'controlled_reference_event': ['Controlled_timing_check_event'],
    'data_event': pairs('Dollar_setup_timing_check Dollar_hold_timing_check Dollar_setuphold_timing_check', 'Timing_check_event'),
    'delayed_reference': ['Delayed_reference'], 'delayed_data': ['Delayed_data'],
    # A.8
    'stream_operator': pairs('Streaming_concatenation', 'SHIFT_LEFT SHIFT_RIGHT'),
    'empty_unpacked_array_concatenation': ['Empty_queue'],
    'tf_call': pairs('Subroutine_call', ID),
    'constant_function_call': ['Constant_primary>Subroutine_call'],
    'function_subroutine_call': ['Primary>Subroutine_call'],
    'system_tf_call': ['Subroutine_call>DOLLAR', 'System_task'],
    'list_of_arguments': ['Argument_list'],
    'method_call': ['Method_call_body'], 'method_call_root': ['Method_call_body'],
    'conditional_expression': ['Expression>QMARK', 'Constant_expression>QMARK'],
    'tagged_union_expression': ['Expression>TAGGED'],
    'inside_expression': ['Expression>INSIDE'],
    'module_path_concatenation': ['Module_path_primary>Module_path_concatenation'],
    'range_expression': ['Array_range_expression'],
    'unary_operator': [],      # filled below
    'binary_operator': [],
    'inc_or_dec_operator': ['PLUSPLUS', 'MINUSMINUS'],
    'number': ['INTEGRAL_NUMBER', 'REAL_NUMBER'],
    'decimal_number': ['#dec', '#dec_base'], 'binary_number': ['#bin'], 'octal_number': ['#oct'], 'hex_number': ['#hex'],
    'unsigned_number': ['#dec'], 'decimal_digit': ['#dec'], 'size': ['#sized'], 'decimal_base': ['#dec_base'],
    'binary_base': ['#bin'], 'octal_base': ['#oct'], 'hex_base': ['#hex'], 'binary_value': ['#bin'], 'octal_value': ['#oct'],
    'hex_value': ['#hex'], 'binary_digit': ['#bin'], 'octal_digit': ['#oct'], 'hex_digit': ['#hex'],
    'x_digit': ['#x'], 'z_digit': ['#z'], 'unbased_unsized_literal': ['#unbased'],
    'fixed_point_number': ['#fixed'], 'exp': ['#exp'], 'sign': ['#exp_sign'],
    'z_or_x': ['#unbased_zx'], 'zero_or_one': [], 'scalar_constant': [],
    'string_literal': ['QUOTED_STRING'], 'quoted_string': ['QUOTED_STRING'], 'quoted_string_item': ['QUOTED_STRING'],
    'triple_quoted_string': ['TRIPLE_QUOTED_STRING', '#triple'], 'triple_quoted_string_item': ['#triple'],
    'string_escape_seq': ['#escape'],
    # A.9
    'comment': ['LINE_COMMENT', 'BLOCK_COMMENT'], 'one_line_comment': ['LINE_COMMENT'], 'block_comment': ['BLOCK_COMMENT'],
    'comment_text': ['#comment_text'],
    'array_identifier': ['Ps_or_hierarchical_array_identifier'],
    'block_identifier': pairs('Seq_block Par_block', ID),
    'c_identifier': pairs('Dpi_import_export', ID),
    'class_variable_identifier': ['Variable_decl_assignment>Class_new'],
    'clocking_identifier': pairs('Clocking_declaration', ID),
    'const_identifier': ['Class_property>CONST'],
    'covergroup_variable_identifier': ['Covergroup_declaration'],
    'cover_point_identifier': pairs('Cover_point', ID), 'cross_identifier': pairs('Cover_cross', ID),
    'formal_identifier': pairs('Let_port_item', ID),
    'generate_block_identifier': pairs('Generate_begin_end_block', ID),
    'hierarchical_net_identifier': ['Ps_or_hierarchical_identifier>Hierarchical_identifier'],
    'hierarchical_tf_identifier': ['Subroutine_call>DOLLAR_ROOT', 'Method_call_body'],
    'index_variable_identifier': ['Foreach_index_select', 'Loop_variables'],
    'interface_port_identifier': ['Type_declaration>Constant_bit_select'],
    'inout_port_identifier': ['Inout_declaration', 'Net_port_header>INOUT'],
    'ps_or_hierarchical_net_identifier': ['Ps_or_hierarchical_identifier'],
    'ps_or_hierarchical_tf_identifier': pairs('Subroutine_call', ID),
    'ps_parameter_identifier': ['Constant_primary>SIMPLE_IDENTIFIER', 'Constant_primary>Package_scope'],
    'specparam_identifier': ['Specparam_assignment'],
    'system_tf_identifier': ['Subroutine_call>DOLLAR', 'System_task'],
    'tf_identifier': pairs('Subroutine_call', ID),
    # terminal_identifier has no entry: only delayed_reference and delayed_data are written with it.
    # array_identifier, covergroup_variable_identifier and formal_identifier are named by no other production.
}
for _k in kind_tests:                                      # operator tokens, by HLC's own naming
    if _k.startswith('=UnaryOp_'):
        RENAMED['unary_operator'].append(_k[1:])
    if _k.startswith('=BinaryOp_'):
        RENAMED['binary_operator'].append(_k[1:])
RENAMED['unary_operator'] += ['BANG', 'TILDA']
RENAMED['binary_operator'] += ['EQUIV', 'NOTEQUAL', 'LOGICAL_AND', 'LOGICAL_OR', 'LESS', 'GREATER', 'SHIFT_LEFT']
