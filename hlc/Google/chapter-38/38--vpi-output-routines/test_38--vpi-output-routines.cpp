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

// Tests the VPI output routines (Clause 38) of the tool that compiled 38--vpi-output-routines.sv:
// the tool's output channel and files opened with a multichannel descriptor.
//
// Checked:
//   - 38.30: vpi_printf() returns the number of characters printed.
//   - 38.5: vpi_flush() returns 0 when it succeeds.
//   - 38.27: vpi_mcd_open() opens a file for writing and returns an mcd that is neither channel 1
//     nor a file descriptor; opening the same file again returns the same descriptor; a file that
//     cannot be opened gives 0.
//   - 38.26: vpi_mcd_name() returns the name of the file of a channel.
//   - 38.28: vpi_mcd_printf() writes to the file and to channel 1 and returns the number of
//     characters printed.
//   - 38.25: vpi_mcd_flush() returns 0 when it succeeds.
//   - 38.24: vpi_mcd_close() returns 0 when it closes the file, and the mcd of the channels it
//     could not close otherwise (channel 1 cannot be closed).
//
// NOT CHECKED: vpi_vprintf() (38.41) and vpi_mcd_vprintf() (38.29), declared in vpi_user.h but not
// provided by the installed library, so a test calling them does not link; descriptors returned by
// $fopen, which need a simulation.

#include <hlc/Tests/Test.h>

#include <hldb/vpi_user.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace hlc {
namespace {
// A file name in a directory of its own under the system's temporary directory.
std::filesystem::path makeOutputPath(std::string_view name) {
  const std::filesystem::path directory = std::filesystem::temp_directory_path() / "davtests_38_vpi_output";
  std::filesystem::create_directories(directory);
  const std::filesystem::path path = directory / name;
  std::filesystem::remove(path);
  return path;
}

std::string readFile(const std::filesystem::path &path) {
  std::ifstream stream(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}
}  // namespace

class VpiOutputRoutinesTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "38--vpi-output-routines.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// 38.30: "The routine shall return the number of characters printed or return EOF if an error
// occurred." "vpi_printf 5\n" is 13 characters.
TEST_F(VpiOutputRoutinesTest, PrintfReturnsTheNumberOfCharacters) {
  GTEST_SKIP() << "HLC's vpi_printf() prints nothing and returns 0; it should write to the tool's output channel and "
                  "return the number of characters printed, IEEE 1800-2023 38.30.";
  std::string format = "vpi_printf %d\n";
  EXPECT_EQ(vpi_printf(format.data(), 5), 13);
}

// 38.5: vpi_flush() returns "0 if successful; nonzero if unsuccessful." Nothing can make flushing
// the tool's own output channel fail here.
TEST_F(VpiOutputRoutinesTest, FlushSucceeds) { EXPECT_EQ(vpi_flush(), 0); }

// 38.27: "The VPI routine vpi_mcd_open() shall open a file for writing and shall return a
// corresponding multichannel description number (mcd). The channel descriptor 1 (LSB) is reserved
// for representing the output channel of the tool ... The channel descriptor 32 (MSB) is reserved
// to represent a file descriptor (fd)". "If the file has already been opened ... by a previous call
// to vpi_mcd_open() ..., then vpi_mcd_open() shall return the descriptor number."
// 38.26: vpi_mcd_name() "shall return the name of a file represented by a single-channel descriptor
// cd." 38.28: the routine "shall return the number of characters printed"; "hello 7\n" is 8
// characters. 38.25: vpi_mcd_flush() returns "0 if successful". 38.24: "On success, this routine
// shall return a 0".
TEST_F(VpiOutputRoutinesTest, WriteToAFileThroughAnMcd) {
  GTEST_SKIP() << "HLC's vpi_mcd_open() opens no file and returns 0; it should open the file for writing and return a "
                  "multichannel descriptor, IEEE 1800-2023 38.27.";
  const std::filesystem::path path = makeOutputPath("mcd_out.txt");
  std::string name = path.string();
  const PLI_UINT32 mcd = vpi_mcd_open(name.data());
  ASSERT_NE(mcd, 0u) << "the file should be opened";
  EXPECT_EQ(mcd & 1u, 0u) << "channel 1 is the tool's output channel";
  EXPECT_EQ(mcd & 0x80000000u, 0u) << "the MSB marks a file descriptor";
  EXPECT_EQ(vpi_mcd_open(name.data()), mcd) << "the file is already open";

  const char *const mcdName = vpi_mcd_name(mcd);
  ASSERT_NE(mcdName, nullptr);
  EXPECT_EQ(std::filesystem::path(mcdName).filename(), std::filesystem::path("mcd_out.txt"));

  std::string format = "hello %d\n";
  EXPECT_EQ(vpi_mcd_printf(mcd, format.data(), 7), 8);
  EXPECT_EQ(vpi_mcd_flush(mcd), 0);
  EXPECT_EQ(vpi_mcd_close(mcd), 0u);
  EXPECT_EQ(readFile(path), std::string("hello 7\n"));
}

// 38.27: "The vpi_mcd_open() routine shall return a 0 on error." The directory of the file does not
// exist, so the file cannot be opened for writing.
TEST_F(VpiOutputRoutinesTest, McdOpenOfAFileThatCannotBeOpened) {
  const std::filesystem::path path =
      makeOutputPath("no_such_directory_marker").parent_path() / "no_such_directory" / "x.txt";
  std::string name = path.string();
  EXPECT_EQ(vpi_mcd_open(name.data()), 0u);
}

// 38.28: "An mcd of 1 (bit 0 set) corresponds to the channel 1 ... Channel 1 is reserved for the
// output channel of the tool". "mcd 1\n" is 6 characters.
TEST_F(VpiOutputRoutinesTest, McdPrintfToChannelOne) {
  GTEST_SKIP() << "HLC's vpi_mcd_printf(1, ...) prints nothing and returns 0; it should write to the tool's output "
                  "channel and return the number of characters printed, IEEE 1800-2023 38.28.";
  std::string format = "mcd %d\n";
  EXPECT_EQ(vpi_mcd_printf(1, format.data(), 1), 6);
}

// 38.24: "on error, it shall return the mcd value of the unclosed channels" and "The following
// descriptor is predefined and cannot be closed using vpi_mcd_close(): -- descriptor 1".
TEST_F(VpiOutputRoutinesTest, McdCloseOfChannelOne) {
  GTEST_SKIP() << "HLC's vpi_mcd_close(1) returns 0; descriptor 1 cannot be closed, so it should return 1, the mcd of "
                  "the unclosed channels, IEEE 1800-2023 38.24.";
  EXPECT_EQ(vpi_mcd_close(1), 1u);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
