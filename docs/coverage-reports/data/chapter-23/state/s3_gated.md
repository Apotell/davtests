| default\_value\_input\_variable | 1 | InstanceUReceivesTheDefault |
| default\_value\_scope | 1 | InstancesReceiveDatainValues |
| parameter\_port\_type\_parameter | 1 | PortAWithTheDefaultT |
| parameter\_port\_typed | 1 | PortAIsNBitsWide |
| parameterized\_ansi | 1 | WidthsWithTheDefaults |
| parameterized\_localparam | 1 | WidthsWithTheDefaults |
| parameterized\_non\_ansi | 1 | WidthsWithTheDefaults |
| items\_generate | 1 | GenerateBlocksAfterElaboration |
| items\_instances | 1 | InstancesAfterElaboration |
| root\_path | 3 | TopLevelInstancesAreAAndTop, LocalPathIsTopABCX, RootPathIsABCX |
| top\_level\_multiple | 5 | TopLevelInstancesAreTopAAndTopB, TopAHoldsInstanceM1OfMid, M1IsNotATopModule, M1HoldsInstanceL1OfLeaf, L1InstancePathIsTopAM1L1 |
| top\_level\_single | 5 | OneTopLevelInstance, TopInstanceIsNamedTop, TopInstanceIsOfModuleTop, TopInstanceIsATopModule, TopInstanceHasNetW |
| top\_level\_ungenerated\_instance | 2 | TopIsTheOnlyTopLevelInstance, ChildIsNotATopLevelInstance |
| forward\_reference | 3 | TopIsTheOnlyTopLevelInstance, TopHoldsU1OfModuleLater, U1HasPortI |
| instance\_array | 4 | TopHoldsModuleArrayU, ArrayUHasSize4, ArrayUHoldsFourCellMs, ElementsAreArrayMembers |
| multiple\_instances | 3 | TopIsTheOnlyTopLevelInstance, TopHoldsFf1Ff2Ff3, AllThreeAreOfModuleFfnand |
| parameter\_assignments | 4 | UDefaultHasW1D2, UOrderedHasW4D8, UNamedHasW1D16, UNamedEmptyHasW1D32 |
| portless\_parentheses | 3 | TopIsTheOnlyTopLevelInstance, TopHoldsU1OfModuleEmptyM, U1HasNoPorts |
