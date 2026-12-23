/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// Command-line tests: the events command-line arguments raise.
//
// Each test suite below reads the command file of one subdirectory, <Name>/<Name>.hlc, which runs
// "-wd ../../../tests/CmdArgs top.sv" followed by the argument under test (quoted in the comment above
// each suite). Every suite passes -nocompile: only the command line is parsed, and the argument may
// make the parse fail. The arguments whose event is raised only while compiling (CacheRejected,
// GlobalTimescale, UndefinedConfig) keep their own test binaries, next to the cache data they use.

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

// -cache afile.txt/cache: a cache directory under a file.
class CmdArgsCacheNotCreatableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "CacheNotCreatable/CacheNotCreatable.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsCacheNotCreatableTest, ReportsCannotCreateCacheDir) {
  EXPECT_NE(findEvent(EventType::CannotCreateCacheDir), nullptr)
      << "CannotCreateCacheDir expected for: a cache directory under a file";
}

// -f .: -f names a directory: it exists but cannot be read.
class CmdArgsCannotOpenForReadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "CannotOpenForRead/CannotOpenForRead.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsCannotOpenForReadTest, ReportsCannotOpenFileForRead) {
  EXPECT_NE(findEvent(EventType::CannotOpenFileForRead, "."), nullptr)
      << "CannotOpenFileForRead expected for: -f names a directory: it exists but cannot be read";
}

// -cd -nocache: -cd followed by another option instead of a directory.
class CmdArgsCdNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "CdNoArg/CdNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsCdNoArgTest, ReportsCdMissingDir) {
  EXPECT_NE(findEvent(EventType::CdMissingDir, "-cd"), nullptr)
      << "CdMissingDir expected for: -cd followed by another option instead of a directory";
}

// -f nosuch.f: -f names a command file that does not exist.
class CmdArgsDashFMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "DashFMissing/DashFMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsDashFMissingTest, ReportsDashFFileDoesNotExist) {
  EXPECT_NE(findEvent(EventType::DashFFileDoesNotExist, "nosuch.f"), nullptr)
      << "DashFFileDoesNotExist expected for: -f names a command file that does not exist";
}

// -d 5: -d with a level out of range.
class CmdArgsDebugLevelBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "DebugLevelBad/DebugLevelBad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsDebugLevelBadTest, ReportsDebugIncorrectLevel) {
  EXPECT_NE(findEvent(EventType::DebugIncorrectLevel, "5"), nullptr)
      << "DebugIncorrectLevel expected for: -d with a level out of range";
}

// -d -nocache: -d followed by another option instead of a level.
class CmdArgsDebugMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "DebugMissing/DebugMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsDebugMissingTest, ReportsDebugMissingLevel) {
  EXPECT_NE(findEvent(EventType::DebugMissingLevel), nullptr)
      << "DebugMissingLevel expected for: -d followed by another option instead of a level";
}

// -fileunit: -fileunit is reported, and so is the log file being created.
class CmdArgsFileUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "FileUnit/FileUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsFileUnitTest, ReportsSeparateCompilationUnitOn) {
  EXPECT_NE(findEvent(EventType::SeparateCompilationUnitOn), nullptr)
      << "SeparateCompilationUnitOn expected for: -fileunit is reported, and so is the log file being created";
  EXPECT_NE(findEvent(EventType::CreatingLogFile), nullptr)
      << "CreatingLogFile expected for: -fileunit is reported, and so is the log file being created";
}

// +incdir+nosuchdir: an include directory that does not exist.
class CmdArgsIncludePathMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "IncludePathMissing/IncludePathMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsIncludePathMissingTest, ReportsIncludePathDoesNotExist) {
  EXPECT_NE(findEvent(EventType::IncludePathDoesNotExist), nullptr)
      << "IncludePathDoesNotExist expected for: an include directory that does not exist";
}

// +incdir+..: an include directory above the working directory.
class CmdArgsInputNotInWorkdirTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "InputNotInWorkdir/InputNotInWorkdir.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsInputNotInWorkdirTest, ReportsInputNotInWorkdir) {
  EXPECT_NE(findEvent(EventType::InputNotInWorkdir, ".."), nullptr)
      << "InputNotInWorkdir expected for: an include directory above the working directory";
}

// -o afile.txt: an output directory that is a file.
class CmdArgsInvalidPathTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "InvalidPath/InvalidPath.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsInvalidPathTest, ReportsInvalidPath) {
  EXPECT_NE(findEvent(EventType::InvalidPath), nullptr)
      << "InvalidPath expected for: an output directory that is a file";
}

// -v nosuch.v: -v names a library file that does not exist.
class CmdArgsLibFileMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LibFileMissing/LibFileMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLibFileMissingTest, ReportsLibraryFileDoesNotExist) {
  EXPECT_NE(findEvent(EventType::LibraryFileDoesNotExist), nullptr)
      << "LibraryFileDoesNotExist expected for: -v names a library file that does not exist";
}

// -v -nocache: -v followed by another option instead of a file.
class CmdArgsLibFileNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LibFileNoArg/LibFileNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLibFileNoArgTest, ReportsLibraryFileMissingFile) {
  EXPECT_NE(findEvent(EventType::LibraryFileMissingFile, "-v"), nullptr)
      << "LibraryFileMissingFile expected for: -v followed by another option instead of a file";
}

// -y nosuchdir: -y names a library directory that does not exist.
class CmdArgsLibPathMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LibPathMissing/LibPathMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLibPathMissingTest, ReportsLibraryPathDoesNotExist) {
  EXPECT_NE(findEvent(EventType::LibraryPathDoesNotExist), nullptr)
      << "LibraryPathDoesNotExist expected for: -y names a library directory that does not exist";
}

// -y -nocache: -y followed by another option instead of a directory.
class CmdArgsLibPathNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LibPathNoArg/LibPathNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLibPathNoArgTest, ReportsLibraryPathMissingPath) {
  EXPECT_NE(findEvent(EventType::LibraryPathMissingPath, "-y"), nullptr)
      << "LibraryPathMissingPath expected for: -y followed by another option instead of a directory";
}

// -l -nocache: -l (deprecated) with no log file name.
class CmdArgsLogFileNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LogFileNoArg/LogFileNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLogFileNoArgTest, ReportsLogFileMissingFile) {
  EXPECT_NE(findEvent(EventType::LogFileMissingFile, "-l"), nullptr)
      << "LogFileMissingFile expected for: -l (deprecated) with no log file name";
}

// -o logdir: the log file cannot be created: logdir/hlc.log is a directory.
class CmdArgsLogNotCreatableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "LogNotCreatable/LogNotCreatable.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsLogNotCreatableTest, ReportsCannotOpenFileForWrite) {
  EXPECT_NE(findEvent(EventType::CannotOpenFileForWrite), nullptr)
      << "CannotOpenFileForWrite expected for: the log file cannot be created: logdir/hlc.log is a directory";
}

// -nosuchoption: an unknown -option.
class CmdArgsMinusArgIgnoredTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "MinusArgIgnored/MinusArgIgnored.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsMinusArgIgnoredTest, ReportsMinusArgIgnored) {
  EXPECT_NE(findEvent(EventType::MinusArgIgnored, "-nosuchoption"), nullptr)
      << "MinusArgIgnored expected for: an unknown -option";
}

// -tar afile.txt: -tar names a file that is not a tar archive.
class CmdArgsMountFailTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "MountFail/MountFail.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsMountFailTest, ReportsFailedToMount) {
  EXPECT_NE(findEvent(EventType::FailedToMount), nullptr)
      << "FailedToMount expected for: -tar names a file that is not a tar archive";
}

// -mt four: -mt with a value that is not a number.
class CmdArgsMtBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "MtBad/MtBad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsMtBadTest, ReportsMtMissingLevel) {
  EXPECT_NE(findEvent(EventType::MtMissingLevel), nullptr)
      << "MtMissingLevel expected for: -mt with a value that is not a number";
}

// -mt 513: -mt with a thread count above the limit.
class CmdArgsMtLevelBadTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "MtLevelBad/MtLevelBad.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsMtLevelBadTest, ReportsMtIncorrectLevel) {
  EXPECT_NE(findEvent(EventType::MtIncorrectLevel, "513"), nullptr)
      << "MtIncorrectLevel expected for: -mt with a thread count above the limit";
}

// -profile -mt 2: -profile reports the number of threads.
class CmdArgsNumberThreadsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "NumberThreads/NumberThreads.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsNumberThreadsTest, ReportsNumberThreads) {
  EXPECT_NE(findEvent(EventType::NumberThreads, "2"), nullptr)
      << "NumberThreads expected for: -profile reports the number of threads";
}

// -o -nocache: -o followed by another option instead of a directory.
class CmdArgsOdirNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "OdirNoArg/OdirNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsOdirNoArgTest, ReportsOutputDirMissingDir) {
  EXPECT_NE(findEvent(EventType::OutputDirMissingDir), nullptr)
      << "OutputDirMissingDir expected for: -o followed by another option instead of a directory";
}

// -o afile.txt/out: an output directory under a file.
class CmdArgsOdirNotCreatableTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "OdirNotCreatable/OdirNotCreatable.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsOdirNotCreatableTest, ReportsCannotCreateOutputDir) {
  EXPECT_NE(findEvent(EventType::CannotCreateOutputDir), nullptr)
      << "CannotCreateOutputDir expected for: an output directory under a file";
}

// +nosuchplusarg: an unknown +argument.
class CmdArgsPlusArgIgnoredTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "PlusArgIgnored/PlusArgIgnored.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsPlusArgIgnoredTest, ReportsPlusArgIgnored) {
  EXPECT_NE(findEvent(EventType::PlusArgIgnored, "+nosuchplusarg"), nullptr)
      << "PlusArgIgnored expected for: an unknown +argument";
}

// -writeppfile -nocache: -writeppfile (deprecated) with no file name.
class CmdArgsPpFileNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "PpFileNoArg/PpFileNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsPpFileNoArgTest, ReportsOutputFileMissingFile) {
  EXPECT_NE(findEvent(EventType::OutputFileMissingFile, "-writeppfile"), nullptr)
      << "OutputFileMissingFile expected for: -writeppfile (deprecated) with no file name";
}

// -tar nosuch.tar: -tar names an archive that does not exist.
class CmdArgsTarMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "TarMissing/TarMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsTarMissingTest, ReportsFileDoesNotExist) {
  EXPECT_NE(findEvent(EventType::FileDoesNotExist), nullptr)
      << "FileDoesNotExist expected for: -tar names an archive that does not exist";
}

// -timescale=: -timescale= with no value.
class CmdArgsTimescaleEmptyTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "TimescaleEmpty/TimescaleEmpty.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsTimescaleEmptyTest, ReportsTimescaleMissingSetting) {
  EXPECT_NE(findEvent(EventType::TimescaleMissingSetting), nullptr)
      << "TimescaleMissingSetting expected for: -timescale= with no value";
}

// -timescale=1xs/1ns: -timescale with a unit that is not s, ms, us, ns, ps or fs (IEEE 1800-2023 Sec 22.7).
class CmdArgsTimescaleBadUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "TimescaleBadUnit/TimescaleBadUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsTimescaleBadUnitTest, ReportsTimescaleInvalidUnit) {
  EXPECT_NE(findEvent(EventType::TimescaleInvalidUnit), nullptr)
      << "TimescaleInvalidUnit expected for: -timescale=1xs/1ns";
}

// nosuch.sv: a source file that does not exist.
class CmdArgsVerilogFileMissingTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "VerilogFileMissing/VerilogFileMissing.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsVerilogFileMissingTest, ReportsVerilogFileDoesNotExist) {
  EXPECT_NE(findEvent(EventType::VerilogFileDoesNotExist), nullptr)
      << "VerilogFileDoesNotExist expected for: a source file that does not exist";
}

// -wd -nocache: -wd followed by another option instead of a directory.
class CmdArgsWdNoArgTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-nocompile", "-f", "WdNoArg/WdNoArg.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(CmdArgsWdNoArgTest, ReportsWdMissingDir) {
  EXPECT_NE(findEvent(EventType::WdMissingDir, "-wd"), nullptr)
      << "WdMissingDir expected for: -wd followed by another option instead of a directory";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
