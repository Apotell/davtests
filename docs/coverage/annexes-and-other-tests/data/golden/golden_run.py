"""Run the checkout's scripts/regression.py with the installed HLC, without its coverage step.

The coverage step measures how much of the source text the model covers. It needs the HLDB Python
module, which the Windows release of HLC does not hold, so the step is left out here: the new logs
have no coverage section, and the script's own PASS/DIFF is decided on the rest of the statistics.
Everything else is the script as it is in the repository; the arguments are its own.
"""
import re, sys, tempfile, types
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(REPO / 'scripts'))
stub, hldb = types.ModuleType('pydavenche'), types.ModuleType('pydavenche.hldb')
hldb.Visitor = type('Visitor', (), {})
stub.hldb = hldb
sys.modules['pydavenche'], sys.modules['pydavenche.hldb'] = stub, hldb

import coverage, regression                                         # noqa: E402

coverage._run_one = lambda args: {}
SEP = re.compile(r'\n(?:#\*\*){40}\n\n')
_stats = regression._get_log_statistics


def stats_without_coverage(filepath):
    if not filepath.is_file():
        return {}
    text = filepath.read_text(encoding='utf-8', errors='replace')
    parts = SEP.split(text)
    keep = [p for p in parts if 'mounts-filepath:' not in p[:2000] or p is parts[0]]
    if len(keep) == len(parts):
        return _stats(filepath)
    with tempfile.TemporaryDirectory() as t:
        f = Path(t) / 'golden.log'
        f.write_text('\n'.join(keep), encoding='utf-8')
        return _stats(f)


regression._get_log_statistics = stats_without_coverage

if __name__ == '__main__':
    import psutil
    if sys.platform == 'win32':
        psutil.Process().nice(psutil.BELOW_NORMAL_PRIORITY_CLASS)       # inherited by hlc and the workers
    sys.exit(regression._main())
