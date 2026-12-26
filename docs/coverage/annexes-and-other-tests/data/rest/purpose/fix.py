"""Corrections of purpose lines, found by checking all 932 lines against the sources and HLC's messages (Dec 26 2026)."""
import glob, json
from pathlib import Path
HERE = Path(__file__).resolve().parent
NO = 'which is illegal; HLC reports no error'
FIX = {
    'Cell/Cell': 'Modules from a library file given with -v, with parameters and assignments selected by generate-if',
    'CondOpLazyEval/CondOpLazyEval': 'Conditional operator in parameters around a division by zero, once in the taken and once in the untaken branch',
    'ConstHighConn/ConstHighConn': ('A 15-bit constant connected to an output port of an instance, ' + NO, {'kind': 'error'}),
    'DefaultAssign/DefaultAssign': 'Assignment pattern with default key in a parameter, an assignment and a port; a variable and a parameter share a name, for which HLC reports no error',
    'DynArrayKind/DynArrayKind': 'Dynamic, associative and queue variable declarations, also combined with fixed unpacked dimensions',
    'Earlgrey_nexysvideo/synth/Earlgrey_nexysvideo': 'Earlgrey FPGA design; the command names the sources outside its working folder, so HLC compiles none of them',
    'ErrorCatalog/chapter-10/10--error_rules': 'Illegal assignment targets and unpacked array concatenations from Clause 10',
    'ErrorCatalog/chapter-31/31--error_rules': 'Timing checks with illegal limits: negative limits of $setup, $hold, $width, $period and others, and negative limits of $setuphold and $recrem whose sum is too small',
    'EvalFuncPack/EvalFuncPack': 'Package constant function called via package scope and explicit import; a constant of a package that is not imported is reported as undeclared',
    'GenIfNamed/GenIfNamed': 'Named generate for loop, without a declaration of its loop variable, containing if-else generate with named blocks',
    'GenerateAssigns/GenerateAssigns': 'Nested if and case generate with the same block labels; one branch uses ~& as a binary operator, which is a syntax error',
    'HierBitSlice/HierBitSlice': (None, {'kind': 'feature'}),
    'HierPathPackedArrayNet/HierPathPackedArrayNet': (None, {'kind': 'feature'}),
    'HierPathTfArg/HierPathTfArg': 'Hierarchical function calls through generate blocks and the top module name; HLC only warns about one call of a function that is not visible there',
    'LeftPadding/LeftPadding': (None, {'kind': 'feature'}),
    'LoopParam/LoopParam': 'Two module parameters defined in terms of each other, ' + NO,
    'LoopParamOver/LoopParamOver': 'Self-referencing and cyclic parameter definitions with a by-name override, ' + NO,
    'NetsAndVariables/Ansi/Class': ('Class with logic, reg and bit variables and rand/randc properties in an ANSI file', {'kind': 'feature'}),
    'PackEnumVal/PackEnumVal': 'Package function called through scope resolution with a plain logic argument for an enum formal, ' + NO,
    'ParamOverload1/ParamOverload1': 'Unpacked array parameter overridden by a too-short pattern and by a scalar, ' + NO,
    'PartSelectParent/PartSelectParent': 'Variable written by a procedural and a continuous assignment through concatenated part-selects, ' + NO,
    'PoundParam/PoundParam': ('Module instances with the parameter override #4 written without parentheses, which the grammar does not allow; HLC reports no error', {'kind': 'error'}),
    'ProcForLoop/ProcForLoop': 'For loops with local int variables and assignment or increment steps; HLC only warns about the call of an undeclared function',
    'Sequence/sequence13': (None, {'clause': '16.7'}),
    'Sequence/sequence14': 'Sequence match items: an expression plus an assignment, an increment and a void function call in parentheses',
    'Sequence/sequence20': (None, {'clause': '16.7'}),
    'Sequence/sequence21': ('Sequence whose formal arguments have the direction input without local, which is a syntax error; positional actual arguments', {'kind': 'error'}),
    'Sequence/sequence22': ('Sequence whose formal arguments have the direction input without local, which is a syntax error; named actual arguments', {'kind': 'error'}),
    'SplitFile/SplitFile': 'Modules with timeunit, timeprecision and timescale directives across files, with duplicate module and class definitions',
    'StructArrayNet/StructArrayNet': ('Packed struct array element selected by an int input as a port connection; HLC reports the int input port as an illegal net type', {'kind': 'feature'}),
    'Ternary/Ternary': 'State machine with a case statement and a conditional operator on registers',
    'TimeUnit/TimeUnit': 'timeunit and timeprecision declarations and duplicate module definitions, which HLC reports; the option -split is ignored',
    'UnitElabExternNested/UnitElabExternNested': ('Nested modules and extern module declarations with wildcard port connections; HLC reports the ports of a non-ANSI extern declaration as not declared', {'kind': 'feature'}),
    'UnsizedPacked/UnsizedPacked': 'Dynamic array of reg, and a reg with an empty packed range [], ' + NO,
    'VarInFunc/VarInFunc': ('Procedural assign to an automatic variable of a function, ' + NO, {'kind': 'error', 'clause': '6.21'}),
    'VirtualClass/VirtualClass': ('Virtual parameterized class with typedefs used through scope resolution, which HLC reports as not defined', {'kind': 'feature'}),
    'VoidFuncReturn/VoidFuncReturn': 'Void function that returns a value and is called as an expression, both illegal; HLC reports no error',
    'cva6/cv32a6_imac_sv32': 'CVA6 32-bit core configuration built from a file list that misses 5 modules, 3 of them cache SRAMs',
    'cva6/cv64a6_imafdc_sv39': 'CVA6 64-bit imafdc core configuration built from a file list that misses 5 modules, 3 of them cache SRAMs',
    'cva6/cv64a6_imafdc_sv39_hpdcache': 'CVA6 64-bit core with HPDcache built from a file list that misses 5 modules, 3 of them cache SRAMs',
    'cva6/cv64a6_imafdch_sv39': 'CVA6 64-bit core with hypervisor extension built from a file list that misses 5 modules, 3 of them cache SRAMs',
    'wav-lpddr-hw/verif/run/Lpddr': 'LPDDR hardware verification project started by a shell script; never run'}
left, log = dict(FIX), []
for f in sorted(glob.glob(str(HERE / 'batch*.json'))):
    d = json.load(open(f, encoding='utf-8'))
    for t in [t for t in left if t in d]:
        text, more = left.pop(t) if isinstance(left[t], tuple) else (left.pop(t), {})
        new = dict(d[t], **({'purpose': text} if text else {}), **more)
        if new != d[t]:
            log.append((t, d[t], new))
            d[t] = new
    json.dump(d, open(f, 'w', encoding='utf-8', newline='\n'), indent=1, ensure_ascii=False)
assert not left, left
for t, a, b in log:
    assert all(ord(c) < 127 for c in b['purpose']) and not b['purpose'].endswith('.'), t
    print(t, {k: (a[k], b[k]) for k in b if a[k] != b[k] and k != 'purpose'}, len(b['purpose']))
print(len(log), 'lines changed')
