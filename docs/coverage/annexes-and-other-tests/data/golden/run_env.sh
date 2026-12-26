export PYTHONUTF8=1 PATH="<davtests>/build/bin:<davtests>/build/lib:$PATH"
PY=<davtests>/out/coverage-report/rest/venv/Scripts/python.exe
REG="$PY <davtests>/out/coverage-report/v2/golden/golden_run.py --build-dirpath <davtests>/build --output-dirpath <davtests>/regression"
