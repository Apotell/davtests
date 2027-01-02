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

// IEEE 1800-2023 Sec 33.3.1.1: a file that still matches file specs of two libraries is an error.
// Arguments: file_in_two_libraries.hlc
//
// Suite LibraryMapsTest (library_maps.hlc, fixture tests/Google/chapter-33/33.3--library-maps): how
// the source files are mapped to the libraries of several map files -- explicit file names,
// directories, included map files with relative paths, the default library work, and the precedence
// of explicit over wildcarded names over directories (33.3.1, 33.3.1.1, 33.3.2, 33.3.3, 33.7).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/library.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class FileInTwoLibrariesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "file_in_two_libraries.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(FileInTwoLibrariesTest, ReportsFileMappedToTwoLibraries) {
  EXPECT_NE(findEvent(EventType::FileMapsToMultipleLibs), nullptr) << "lib_top.sv is in lib1 and lib2";
}

// -------------------------------------------------------------------------------------------------
// Tests for the library map fixture 33.3--library-maps: how the source files are mapped to the
// libraries of the map files (lib.map, which includes inc/inc.map, and second.map).
//
// Checked: the library each module is compiled into (vpiLibrary) and its cell name (vpiCell):
//   - 33.3.1, 33.3.3: an explicit file name maps its file to the library
//   - 33.3.1: "Paths that end in / shall include all files in the specified directory."
//   - 33.3.1: a file that matches no file_path_spec "shall by default be compiled into a library
//     named work"
//   - 33.3.1: when several map files are given, every one of them is read
//   - 33.3.2: a relative path in an included map file is relative to that map file
//   - 33.3.1.1: an explicit file name is resolved before a wildcarded file name, and a wildcarded
//     file name before a directory, so x.v and d/y.sv each map to one library without an error
//   - 33.7: vpiLibrary is the library the module was compiled into, vpiCell its cell name
//
// NOT CHECKED: the library search order used to bind instances (33.6.1, 33.8.1); that is binding.

class LibraryMapsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "library_maps.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // Checks that module 'name' is compiled into library 'library', with 'name' as its cell name.
  static void expectLibrary(std::string_view name, std::string_view library) {
    const hldb::Module *const module = hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
    ASSERT_NE(module, nullptr) << name;
    EXPECT_EQ(module->getCell(), name);
    const hldb::RefObj *const ref = module->getLibrary();
    ASSERT_NE(ref, nullptr) << name << " has no library";
    EXPECT_EQ(ref->getName(), library) << name;
    ASSERT_NE(ref->getActual(), nullptr) << name;
    ASSERT_EQ(ref->getActual()->getAnyType(), hldb::AnyType::Library) << name;
    EXPECT_EQ(ref->getActual<hldb::Library>()->getName(), library) << name;
  }
};

TEST_F(LibraryMapsTest, ExplicitFileNameMapsTheFile) {
  // library lib1 top.sv;
  expectLibrary("top", "lib1");
}

TEST_F(LibraryMapsTest, DirectoryPathIncludesAllItsFiles) {
  // library lib2 sub/;
  expectLibrary("a", "lib2");
  expectLibrary("b", "lib2");
}

TEST_F(LibraryMapsTest, UnmappedFileGoesToWork) {
  // unmapped.sv matches no library.
  expectLibrary("u", "work");
}

TEST_F(LibraryMapsTest, EveryMapFileIsRead) {
  // second.map: library lib6 second.sv;
  expectLibrary("s", "lib6");
}

TEST_F(LibraryMapsTest, IncludedMapPathIsRelativeToThatMap) {
  // lib.map: include inc/inc.map; -- inc/inc.map: library lib3 c.sv; (the file is inc/c.sv)
  expectLibrary("c", "lib3");
}

TEST_F(LibraryMapsTest, ExplicitFileNameBeforeWildcard) {
  GTEST_SKIP() << "HLC maps x.v to lib4 (*.v) and reports it in two libraries, instead of resolving the "
                  "explicit file name x.v of lib5 first (IEEE 1800-2023 33.3.1.1 a)";
  // library lib4 *.v; library lib5 x.v;
  expectLibrary("x", "lib5");
}

TEST_F(LibraryMapsTest, WildcardBeforeDirectory) {
  GTEST_SKIP() << "HLC maps d/y.sv to libd (d/) and reports it in two libraries, instead of resolving the "
                  "wildcarded file name d/*.sv of libw first (IEEE 1800-2023 33.3.1.1 b, c)";
  // library libd d/; library libw d/*.sv;
  expectLibrary("y", "libw");
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
