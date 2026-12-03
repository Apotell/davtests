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

#include <hlc/Common/Session.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/module.h>
#include <hldb/net.h>
#include <hldb/port.h>
#include <hldb/variable.h>
#include <hldb/vpi_user.h>

namespace hlc {
class AaFirstTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "AaFirstTest.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(AaFirstTest, default) {
  const hldb::Module *const module = hldb::findByDefName<hldb::Module>("top", m_design->getAllModules());
  ASSERT_NE(module, nullptr) << "Module is null";

  const hldb::Port *const port = hldb::findByName<hldb::Port>("a", module->getPorts());
  ASSERT_NE(port, nullptr) << "Port is null";

  // Per IEEE 1800-2023 Sec 23.2.2.3, an ANSI "input" port always defaults to
  // a net (the explicit data type "logic" does not change this -- only an
  // "output" port with an explicit data type defaults to a variable). With
  // no `default_nettype` override in effect, that net is a wire.
  const hldb::Net *const net = hldb::findByName<hldb::Net>("a", module->getNets());
  ASSERT_NE(net, nullptr) << "Net is null";
  EXPECT_EQ(net->getNetType(), vpiWire);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("a", module->getVariables()), nullptr)
      << "'a' is an input port -- it must not also appear in vpiVariables";
}

// "bottom b (a);" names a module that is never defined, so the ordered connection has no
// formal port to bind to and its port side stays unnamed (LintInvalidName, no location).
TEST_F(AaFirstTest, ConnectionToUndefinedModuleHasUnnamedPort) {
  EXPECT_NE(findEvent(EventType::LintInvalidName), nullptr)
      << "the ordered connection of 'b' to the undefined module 'bottom' has no port";
}

TEST_F(AaFirstTest, UnresolvedNamesAreReported) {
  EXPECT_NE(findEvent(EventType::UnsupportedTypespec, "bottom", 5, 3), nullptr)
      << "the named type, module or interface is declared nowhere in the compiled sources (IEEE 1800-2023 23.3.2, 6.3)";
}

// HLC reports preprocessing and parsing each source file, and compiling each module.
TEST_F(AaFirstTest, ReportsCompileProgress) {
  EXPECT_NE(findEvent(EventType::PpProcessingSourceFile), nullptr);
  EXPECT_NE(findEvent(EventType::PaProcessingSourceFile), nullptr);
  EXPECT_NE(findEvent(EventType::CompCompileModule, "top", 3, 1), nullptr);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
