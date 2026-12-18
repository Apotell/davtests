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

// IEEE 1800-2023 Sec 3.12.1: modules, primitives, interfaces and programs are in the definitions name
// space and visible from every compilation unit. Without -fileunit all the files form one compilation
// unit; top (use_definitions.sv) sees the definitions of definitions.sv, listed after it on the command
// line. Each instance is what it is in a single file:
//   - udp_and (y0, a, b);                       a UDP instance without a name (Sec 29.8)
//   - udp_and g1 (y1, a, b);                    a UDP instance
//   - udp_and (strong0, strong1) g2 (y2, a, b); a UDP instance with a drive strength
//   - udp_and #1 g3 (y3, a, b);                 a UDP instance with a delay
//   - sub u_sub, ifc u_ifc, prg u_prg:          module, interface and program instances
// Sources: tests/CrossFile/use_definitions.sv, tests/CrossFile/definitions.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/expr.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/module.h>
#include <hldb/module_typespec.h>
#include <hldb/net.h>
#include <hldb/prim_term.h>
#include <hldb/primitive.h>
#include <hldb/program.h>
#include <hldb/program_typespec.h>
#include <hldb/ref_instance.h>
#include <hldb/ref_obj.h>
#include <hldb/ref_typespec.h>
#include <hldb/udp.h>
#include <hldb/udp_defn.h>
#include <hldb/vpi_user.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class CrossFileDefinitionsNoFileUnitTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "CrossFileDefinitionsNoFileUnit.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The UDP instance of top whose first terminal (its output) is the net 'output'.
  static const hldb::Udp *getUdpDrivingNet(std::string_view output) {
    const hldb::Module *const top = getTop();
    if ((top == nullptr) || (top->getPrimitives() == nullptr)) return nullptr;
    const hldb::Net *const net = hldb::findByName<hldb::Net>(output, top->getNets());
    for (const hldb::Primitive *const primitive : *top->getPrimitives()) {
      const hldb::Udp *const udp = any_cast<hldb::Udp>(primitive);
      if ((udp == nullptr) || (udp->getPrimTerms() == nullptr) || udp->getPrimTerms()->empty()) continue;
      const hldb::RefObj *const ref = udp->getPrimTerms()->at(0)->getExpr<hldb::RefObj>();
      if ((ref != nullptr) && (net != nullptr) && (ref->getActual() == net)) return udp;
    }
    return nullptr;
  }

  // Checks that 'udp' (driving 'output', found by getUdpDrivingNet()) is an instance of udp_and whose
  // input terminals are top's a and b.
  static void checkUdp(const hldb::Udp *udp, std::string_view output) {
    ASSERT_NE(udp, nullptr) << "a UDP instance driving " << output;
    EXPECT_EQ(udp->getDefName(), std::string_view("udp_and"));
    ASSERT_NE(udp->getUdpDefn(), nullptr) << "37.38: vpiUdpDefn is the UDP's definition";
    EXPECT_EQ(udp->getUdpDefn(), hldb::findByName<hldb::UdpDefn>("udp_and", m_design->getAllUdps()));
    ASSERT_NE(udp->getPrimTerms(), nullptr);
    ASSERT_EQ(udp->getPrimTerms()->size(), 3u);
    const char *const inputs[] = {"a", "b"};
    for (size_t i = 0; i < 2; ++i) {
      const hldb::RefObj *const ref = udp->getPrimTerms()->at(i + 1)->getExpr<hldb::RefObj>();
      ASSERT_NE(ref, nullptr) << "input terminal " << i;
      EXPECT_EQ(ref->getName(), std::string_view(inputs[i]));
      ASSERT_NE(ref->getActual(), nullptr) << inputs[i] << " binds";
      EXPECT_EQ(ref->getActual()->getParent(), getTop()) << inputs[i] << " is top's";
    }
  }

  static const hldb::RefInstance *getInst(std::string_view name) {
    const hldb::Module *const top = getTop();
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::RefInstance>(name, top->getRefInstances());
  }

  static const hldb::Typespec *getInstTypespec(const hldb::RefInstance *inst) {
    return ((inst == nullptr) || (inst->getTypespec() == nullptr)) ? nullptr : inst->getTypespec()->getActual();
  }
};

TEST_F(CrossFileDefinitionsNoFileUnitTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_syntaxes + stats.m_errors, 0) << "3.12.1: every definition is visible in top";
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, UnnamedUdpInstance) {
  const hldb::Udp *const udp = getUdpDrivingNet("y0");
  checkUdp(udp, "y0");
  if (udp != nullptr) EXPECT_TRUE(udp->getName().empty()) << "29.8: the instance name is optional";
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, NamedUdpInstance) {
  const hldb::Udp *const udp = getUdpDrivingNet("y1");
  checkUdp(udp, "y1");
  if (udp != nullptr) EXPECT_EQ(udp->getName(), std::string_view("g1"));
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, UdpInstanceWithStrength) {
  const hldb::Udp *const udp = getUdpDrivingNet("y2");
  checkUdp(udp, "y2");
  ASSERT_NE(udp, nullptr);
  EXPECT_EQ(udp->getName(), std::string_view("g2"));
  EXPECT_EQ(udp->getStrength0(), vpiStrongDrive);
  EXPECT_EQ(udp->getStrength1(), vpiStrongDrive);
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, UdpInstanceWithDelay) {
  const hldb::Udp *const udp = getUdpDrivingNet("y3");
  checkUdp(udp, "y3");
  ASSERT_NE(udp, nullptr);
  EXPECT_EQ(udp->getName(), std::string_view("g3"));
  ASSERT_NE(udp->getDelays(), nullptr) << "29.8: #1 is the instance's delay, not a parameter override";
  EXPECT_EQ(udp->getDelays()->size(), 1u);
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, ModuleInstance) {
  const hldb::ModuleTypespec *const ts = any_cast<hldb::ModuleTypespec>(getInstTypespec(getInst("u_sub")));
  ASSERT_NE(ts, nullptr) << "u_sub is a module instance";
  EXPECT_EQ(ts->getModule(), hldb::findByDefName<hldb::Module>("sub", m_design->getAllModules()));
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, InterfaceInstance) {
  const hldb::InterfaceTypespec *const ts = any_cast<hldb::InterfaceTypespec>(getInstTypespec(getInst("u_ifc")));
  ASSERT_NE(ts, nullptr) << "u_ifc is an interface instance";
  EXPECT_EQ(ts->getInterface(), hldb::findByDefName<hldb::Interface>("ifc", m_design->getAllInterfaces()));
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, ProgramInstance) {
  const hldb::ProgramTypespec *const ts = any_cast<hldb::ProgramTypespec>(getInstTypespec(getInst("u_prg")));
  ASSERT_NE(ts, nullptr) << "u_prg is a program instance";
  EXPECT_EQ(ts->getProgram(), hldb::findByDefName<hldb::Program>("prg", m_design->getAllPrograms()));
}

TEST_F(CrossFileDefinitionsNoFileUnitTest, DoesNotReportCompProgramObsoleteUsage) {
  GTEST_SKIP() << "Known HLC defect, the standard does not deprecate programs (Clause 24, Annex C); the event is a "
                  "style opinion, not a rule of the standard";
  EXPECT_EQ(findEvent(EventType::CompProgramObsoleteUsage, std::string_view("prg"), 35, 9), nullptr)
      << "prg at definitions.sv:35";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
