| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 8.4--instantiation · 24/24 | ? | ? | none | ? |
| 8.5--parameters · 19/19 | ? | ? | none | ? |
| 8.5--properties · 23/23 | ? | ? | none | ? |
| 8.5--properties_enum · 27/28, 1 failed | ? | ? | none | ? |
| 8.6--methods · 30/30 | ? | ? | none | ? |
| undefined_class_member · 4/4 | ? | ? | `[WRN:DV8514] 28:10: Failed to bind "g".` • `[WRN:DV8514] 32:16: Failed to bind "randomize".` • `[WRN:DV8514] 41:7: Failed to bind "g".` • `[WRN:DV8514] 43:7: Failed to bind "srandom".` • `[WRN:DV8514] 45:11: Failed to bind "nope".` • `[WRN:DV8514] 46:7: Failed to bind "nope2".` • `[ERR:CP5833] 28:10: Function "g" is not defined for variable this, 23:1: type definition.` • `[ERR:DV8504] 32:11: Null Actual: id:63, type:MethodFuncCall, name:randomize, relation:vpiOperand.` • `[ERR:CP5833] 41:7: Function "g" is not defined for variable c, 23:1: type definition.` • `[ERR:DV8504] 43:5: Null Actual: id:101, type:MethodFuncCall, name:srandom, relation:vpiStmt.` • `[ERR:CP5936] 45:11: Undefined member nope.` • `[ERR:CP5936] 46:7: Undefined member nope2.` | ? |
| 8.7--constructor · 22/22 | ? | ? | `[ERR:CP5887] 25:12: Explicit static or automatic required for test_obj.` | ? |
| 8.7--constructor_param · 23/23 | ? | ? | `[ERR:CP5887] 25:12: Explicit static or automatic required for test_obj.` | ? |
| 8.7--constructor_super · 35/35 | ? | ? | none | ? |
| 8.8--typed_constructor · 28/28 | ? | ? | none | ? |
| 8.8--typed_constructor_param · 33/33 | ? | ? | none | ? |
| 8.9--static_properties · 22/22 | ? | ? | none | ? |
| 8.10--static_methods · 28/28 | ? | ? | none | ? |
| 8.11--this · 20/20 | ? | ? | none | ? |
| 8.12--assignment · 28/28 | ? | ? | none | ? |
| 8.12--shallow_copy · 28/28 | ? | ? | none | ? |
| 8.13--inheritance · 40/40 | ? | ? | none | ? |
| 8.14--override_member · 47/47 | ? | ? | none | ? |
| 8.15--super · 43/43 | ? | ? | none | ? |
| 8.15--super-default-new · 37/37 | ? | ? | none | ? |
| 8.16--cast_func · 14/15, 1 failed | ? | ? | none | ? |
| 8.17--constructor_const_arg · 16/16 | ? | ? | none | ? |
| 8.18--var_local · 6/6 | ? | ? | none | ? |
| 8.18--var_protected · 6/6 | ? | ? | none | ? |
| illegal_member_access · 5/5 | ? | ? | `[ERR:CP5912] 41:7: Illegal access to secret.` • `[ERR:CP5912] 46:7: Illegal access to prot.` • `[ERR:CP5912] 47:5: Illegal access to lf.` • `[ERR:CP5912] 53:7: Illegal access to secret.` • `[ERR:CP5912] 55:5: Illegal access to pf.` | ? |
| 8.19--global_constant · 6/6 | ? | ? | none | ? |
| 8.19--instance_constant · 8/9, 1 failed | ? | ? | `[ERR:CP5883] 19:4: Illegal assignment to constant c.` | ? |
| 8.19--instance_constant_init · 2/3, 1 failed | ? | ? | `[ERR:CP5883] 27:14: Illegal assignment to constant ic.` • `[ERR:CP5883] 28:12: Illegal assignment to constant ic.` • `[ERR:CP5883] 30:12: Illegal assignment to constant jc.` • `[ERR:CP5883] 31:12: Illegal assignment to constant jc.` • `[ERR:CP5883] 32:18: Illegal assignment to constant jc.` • `[ERR:CP5883] 53:5: Illegal assignment to constant ic.` | ? |
| 8.20--virtual_method · 12/12 | ? | ? | none | ? |
| 8.21--abstract_class · 9/9 | ? | ? | none | ? |
| 8.21--abstract_class_inst · 5/5 | ? | ? | `[ERR:CP5914] 32:14: Illegal construction of base_cls.` | ? |
| 8.22--dynamic_method_lookup · 10/10 | ? | ? | none | ? |
| 8.23--scope_resolution · 12/12 | ? | ? | none | ? |
| duplicate_inner_class · 1/1 | ? | ? | `[ERR:CP5825] 22:3: Multiply defined inner class "inner", 20:3: previous definition.` | ? |
| 8.24--out_of_block_methods · 17/17 | ? | ? | none | ? |
| method_signature_mismatch · 4/4 | ? | ? | `[ERR:CP5916] 28:1: Out-of-block declaration does not match its prototype: f, 20:10: prototype.` • `[ERR:CP5916] 29:1: Out-of-block declaration does not match its prototype: t, 21:10: prototype.` • `[ERR:CP5913] 33:11: Virtual method override does not match its prototype: v2, 24:11: base declaration.` • `[ERR:CP5913] 34:3: Virtual method override does not match its prototype: v3, 25:16: base declaration.` | ? |
| misplaced_extern_declaration · 5/5 | ? | ? | `[ERR:CP5917] 18:6: Out-of-block declaration must follow its class in the same scope: early.` • `[ERR:CP5917] 40:12: Out-of-block declaration must follow its class in the same scope: wrong.` • `[ERR:CP5917] 41:3: Out-of-block declaration must follow its class in the same scope: c_wrong.` | ? |
| 8.25--parametrized_class_extend · 8/9, 1 skipped | ? | ? | none | ? |
| 8.25.1--parametrized_class_invalid_scope_resolution · 2/3, 1 skipped | ? | ? | none | ? |
| 8.25.1--parametrized_class_scope_resolution · 5/5 | ? | ? | none | ? |
| illegal_inheritance · 5/5 | ? | ? | `[ERR:CP5918] 29:26: Illegal inheritance: IA.` • `[ERR:CP5918] 31:32: Illegal inheritance: Base.` • `[ERR:CP5918] 33:26: Illegal inheritance: Base.` • `[ERR:CP5918] 35:35: Illegal inheritance: T.` • `[ERR:CP5918] 37:42: Illegal inheritance: T.` | ? |
| 8.26.2--implements · 7/7 | ? | ? | none | ? |
| 8.26.2--implements_extends · 17/17 | ? | ? | `[WRN:CP5945] 43:3: Return value of function method is unused.` | ? |
| 8.26.2--implements_multiple · 12/12 | ? | ? | none | ? |
| 8.26.3--type_access_extends · 8/8 | ? | ? | none | ? |
| 8.26.3--type_access_implements · 8/8 | ? | ? | none | ? |
| 8.26.3--type_access_implements_invalid · 6/6 | ? | ? | `[ERR:DL2510] 24:31: Unknown or undefined type "int_t".` • `[ERR:CP5948] 33:3: Missing argument for formal val.` | ? |
| 8.26.4--illegal_forward_def_implements · 5/6, 1 skipped | ? | ? | `[ERR:CP5878] 21:31: Illegal scope resolution prefix ihello.` • `[ERR:CP5948] 35:3: Missing argument for formal val.` | ? |
| 8.26.4--illegal_implements_parameter · 4/4 | ? | ? | `[ERR:CP5918] 23:44: Illegal inheritance: T.` • `[ERR:CP5948] 33:3: Missing argument for formal val.` | ? |
| 8.26.5--cast_between_interface_classes · 13/13 | ? | ? | none | ? |
| 8.26.5--implemented_class_handle · 9/9 | ? | ? | none | ? |
| 8.26.5--invalid_interface_instantiation · 3/3 | ? | ? | `[ERR:CP5914] 25:9: Illegal construction of ihello.` | ? |
| 8.26.6.1--name_conflict_resolved · 8/8 | ? | ? | none | ? |
| 8.26.6.1--name_conflict_unresolved · 5/6, 1 skipped | ? | ? | none | ? |
| 8.26.6.2--parameter_type_conflict · 7/7 | ? | ? | none | ? |
| 8.26.6.2--parameter_type_conflict_unresolved · 4/5, 1 skipped | ? | ? | none | ? |
| 8.26.6.3--diamond_relationship · 8/8 | ? | ? | none | ? |
| 8.26.6.3--diamond_relationship_parametrized · 5/7, 2 skipped | ? | ? | none | ? |
| 8.26.7--partial_implementation · 11/11 | ? | ? | none | ? |
| 8.27--forward_declaration · 5/6, 1 skipped | ? | ? | none | ? |
