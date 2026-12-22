| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 8.4 | 1 | 24 | 24 | 0 | 0 | 0 | 0 |
| 8.5 | 3 | 70 | 69 | 1 | 0 | 0 | 0 |
| 8.6 | 2 | 34 | 34 | 0 | 0 | 0 | 0 |
| 8.7 | 3 | 80 | 80 | 0 | 0 | 0 | 0 |
| 8.8 | 2 | 61 | 61 | 0 | 0 | 0 | 0 |
| 8.9 | 1 | 22 | 22 | 0 | 0 | 0 | 0 |
| 8.10 | 1 | 28 | 28 | 0 | 0 | 0 | 0 |
| 8.11 | 1 | 20 | 20 | 0 | 0 | 0 | 0 |
| 8.12 | 2 | 56 | 56 | 0 | 0 | 0 | 0 |
| 8.13 | 1 | 40 | 40 | 0 | 0 | 0 | 0 |
| 8.14 | 1 | 47 | 47 | 0 | 0 | 0 | 0 |
| 8.15 | 2 | 80 | 80 | 0 | 0 | 0 | 0 |
| 8.16 | 1 | 15 | 14 | 1 | 0 | 0 | 0 |
| 8.17 | 1 | 16 | 16 | 0 | 0 | 0 | 0 |
| 8.18 | 3 | 17 | 17 | 0 | 0 | 0 | 0 |
| 8.19 | 3 | 18 | 16 | 2 | 0 | 0 | 0 |
| 8.20 | 1 | 12 | 12 | 0 | 0 | 0 | 0 |
| 8.21 | 2 | 14 | 14 | 0 | 0 | 0 | 0 |
| 8.22 | 1 | 10 | 10 | 0 | 0 | 0 | 0 |
| 8.23 | 2 | 13 | 13 | 0 | 0 | 0 | 0 |
| 8.24 | 3 | 26 | 26 | 0 | 0 | 0 | 0 |
| 8.25 | 1 | 9 | 8 | 0 | 1 | 0 | 0 |
| 8.25.1 | 2 | 8 | 7 | 0 | 1 | 0 | 0 |
| 8.26 | 1 | 5 | 5 | 0 | 0 | 0 | 0 |
| 8.26.2 | 3 | 36 | 36 | 0 | 0 | 0 | 0 |
| 8.26.3 | 3 | 22 | 22 | 0 | 0 | 0 | 0 |
| 8.26.4 | 2 | 10 | 9 | 0 | 1 | 0 | 0 |
| 8.26.5 | 3 | 25 | 25 | 0 | 0 | 0 | 0 |
| 8.26.6.1 | 2 | 14 | 13 | 0 | 1 | 0 | 0 |
| 8.26.6.2 | 2 | 12 | 11 | 0 | 1 | 0 | 0 |
| 8.26.6.3 | 2 | 15 | 13 | 0 | 2 | 0 | 0 |
| 8.26.7 | 1 | 11 | 11 | 0 | 0 | 0 | 0 |
| 8.27 | 1 | 6 | 5 | 0 | 1 | 0 | 0 |
| **Total** | **60** | **876** | **864** | **4** | **8** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 8.5--properties_enum | ClassPropertiesEnumTest.EnumTypespecBaseTypeDefaultsToInt | FAIL | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.5--properties_enum/test_8.5--properties_enum.cpp:255 / Expected: (e->getBaseTypespec()) != (nullptr), actual: NULL vs (nullptr) / 6.19: 'In the absence of a data type declaration, the default data type shall be int.' |
| 8.16--cast_func | ClassCastFuncTest.EnumTypespecBaseTypeDefaultsToInt | FAIL | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.16--cast_func/test_8.16--cast_func.cpp:180 / Expected: (e->getBaseTypespec()) != (nullptr), actual: NULL vs (nullptr) / enum with no explicit base type should still get an implicit 'int' RefTypespec (IEEE 1800-2023 6.19) |
| 8.19--instance_constant | ClassInstanceConstantTest.CompilesWithoutErrors | FAIL | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.19--instance_constant/test_8.19--instance_constant.cpp:220 / Expected equality of these values: /   stats.m_errors /     Which is: 1 /   0 |
| 8.19--instance_constant_init | InstanceConstantInitTest.CompilesWithoutErrors | FAIL | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.19--instance_constant_init/test_8.19--instance_constant_init.cpp:108 / Expected equality of these values: /   stats.m_errors /     Which is: 6 /   0 |
| 8.25--parametrized_class_extend | ParametrizedClassExtendTest.DefinitionBaseIsBaseClsFive | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.25--parametrized_class_extend/test_8.25--parametrized_class_extend.cpp:218 / HLC binds the 'extends base_cls #(5)' of the ext_cls definition itself to the base_cls definition (default b = 20), so 'class ext_cls #(int e = 25) extends base_cls #(5)' derives from a base with b = 20; should derive from the base_cls specialization with b = 5, th |
| 8.25.1--parametrized_class_invalid_scope_resolution | ParametrizedClassInvalidScopeResolutionTest.UnspecializedScopePrefixIsReported | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.25.1--parametrized_class_invalid_scope_resolution/test_8.25.1--parametrized_class_invalid_scope_resolution.cpp:112 / HLC accepts '$display(par_cls::b);' in the module without a diagnostic, binding 'par_cls' to the class with its default parameter values; should report an illegal scope resolution prefix, since outside its declaration a param |
| 8.26.4--illegal_forward_def_implements | IllegalForwardDefImplementsTest.ReportsImplementingForwardTypedef | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.26.4--illegal_forward_def_implements/test_8.26.4--illegal_forward_def_implements.cpp:95 / HLC accepts 'typedef interface class ihello; class Hello implements ihello; ... endclass interface class ihello; ... endclass' without diagnosing the implements clause; should report an illegal inheritance from ihello per IEEE 1800-2023 Sec 8.26.4 (a c |
| 8.26.6.1--name_conflict_unresolved | NameConflictUnresolvedTest.ReportsHelloOverrideMismatch | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.26.6.1--name_conflict_unresolved/test_8.26.6.1--name_conflict_unresolved.cpp:163 / HLC accepts 'class Hello implements ihello, itest' with a single 'function void hello()' although itest declares 'pure virtual function int hello()'; should report that Hello's hello is not a valid override of itest's prototype per IEEE 1800-2023 Sec 8.26.6.1 |
| 8.26.6.2--parameter_type_conflict_unresolved | ParameterTypeConflictUnresolvedTest.ReportsUnresolvedInheritedTypeT | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.26.6.2--parameter_type_conflict_unresolved/test_8.26.6.2--parameter_type_conflict_unresolved.cpp:125 / HLC accepts 'interface class ic3#(type TYPE = logic) extends ic1#(TYPE), ic2#(TYPE); endclass' where ic1 and ic2 both declare 'type T'; should report the unresolved inherited name T in ic3 (resolved only by a declaration such as 'typedef T |
| 8.26.6.3--diamond_relationship_parametrized | DiamondRelationshipParametrizedTest.IbaseOfBitAndIbaseOfStringAreDistinctTypes | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.26.6.3--diamond_relationship_parametrized/test_8.26.6.3--diamond_relationship_parametrized.cpp:182 / HLC binds both 'ibase#(bit)' (base of ic1) and 'ibase#(string)' (base of ic2) to the generic ibase definition, whose fn takes a T; should bind each to its own specialization of ibase, with fn taking a bit and a string respectively, per IEEE  |
| 8.26.6.3--diamond_relationship_parametrized | DiamondRelationshipParametrizedTest.ReportsInheritedNameConflictFn | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.26.6.3--diamond_relationship_parametrized/test_8.26.6.3--diamond_relationship_parametrized.cpp:221 / HLC accepts 'interface class ic3 extends ic1, ic2;' where ic1 extends ibase#(bit) and ic2 extends ibase#(string); should report the unresolved inherited name fn in ic3, since 'fn(bit val)' and 'fn(string val)' come from two distinct interfac |
| 8.27--forward_declaration | ForwardDeclarationTest.ForwardTypedefResolvesToClassC2 | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-8/8.27--forward_declaration/test_8.27--forward_declaration.cpp:125 / HLC records 'typedef class C2;' as a forward type with no link to the class C2 defined later in the same module; should resolve to that class per IEEE 1800-2023 Sec 6.18, 8.27. Fix pending. |
