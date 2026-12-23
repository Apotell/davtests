# Davenche Test Suite

Test suite for Apotell's Davenche suite, a SystemVerilog front-end preprocessor, parser, and compiler. More information can be found at [davenche.com](https://davenche.com)

## Repository layout

```
hlc/                    Test command files (.hlc) and golden reference logs (.log)
                        hlc/<group>/<test>/<test>.hlc      — compiler command line
                        hlc/<group>/<test>/<test>.log      — expected output (golden)
                        hlc/<group>/<test>/test_<test>.cpp — gtest test suite

tests/                  SystemVerilog source files referenced by the .hlc files

scripts/                Regression and utility scripts
                        regression.py   — run the full test suite
                        summarize.py    — aggregate results across shards

third_party/UVM/        UVM library copies used by tests that require them
third_party/gooletest/  [Google Test Library ](https://github.com/google/googletest)
```

Each `.hlc` file contains a command line with a `-wd` option that points back to the corresponding source directory under `tests/`, making individual tests runnable standalone without going through the regression harness.

## Running regression locally

```bash
python3 scripts/regression.py \
  --build-dirpath <path-to-build> \
  --hlc-filepath hlc \
  --reducer-filepath hldb-reduce \
  --output-dirpath regression \
  --jobs $(nproc)
```

## GitHub CI Workflow

Regression runs are triggered automatically via `repository_dispatch` from code repos after a successful build. Results are published as workflow artifacts.

## License

Copyright 2020 Apotell. Portions derived from work by Alain Dargelas (2019).
Licensed under the [Apache License, Version 2.0](LICENSE).
