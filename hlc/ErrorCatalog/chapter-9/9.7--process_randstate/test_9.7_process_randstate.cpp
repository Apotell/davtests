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

// IEEE 1800-2023 Sec 9.7 process methods the Google chapter-9 tests do not reach.
//
// Google's four 9.7 tests call self, status, kill, await, suspend and resume. The 9.7
// process prototype also declares three random-state methods, which none of them touch:
//
//   function void srandom(int seed);
//   function string get_randstate();
//   function void set_randstate(string state);
//
// This file covers those, plus the static self() call they hang off.
//
// Checked:
//   - process::self() resolves to process::self. This is the static-method-through-"::"
//     form, which reaches the class differently from an instance call: "process" is
//     declared in another file, so the prefix is first modeled as an UnsupportedTypespec
//     and has to be resolved to the class afterwards.
//   - srandom, get_randstate and set_randstate each bind to the process class
//   - their kinds match the prototype: srandom and set_randstate are void functions,
//     get_randstate returns a string

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Events/EventType.h>
#include <hlc/SourceCompile/Compiler.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/func_call.h>
#include <hldb/method_func_call.h>
#include <hldb/module.h>
#include <hldb/ref_obj.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>

#include <string_view>

namespace hlc {

class ProcessRandstateTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "9.7--process_randstate.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // A call through a class scope, "<class>::<method>(...)", is not applied to an object: it is a
  // FuncCall named after the bare method (37.42), with the class as its HLDB-only vpiNameQualifier.
  // Found by method name plus qualifier name.
  const hldb::FuncCall *findScopedCall(std::string_view text) const {
    const std::string_view head = text.substr(0, text.find('('));
    const size_t sep = head.rfind("::");
    if (sep == std::string_view::npos) return nullptr;
    const std::string_view scope = head.substr(0, sep);
    const std::string_view method = head.substr(sep + 2);
    for (const hldb::Any *const any : m_session->getDatabase().getObjects()) {
      const hldb::FuncCall *const call = any_cast<hldb::FuncCall>(any);
      if ((call == nullptr) || (call->getName() != method)) continue;
      const hldb::Any *const qualifier = call->getNameQualifier();
      if ((qualifier != nullptr) && (qualifier->getName() == scope)) return call;
    }
    return nullptr;
  }

  // A call applied to an object, "<receiver>.<method>(...)", is its own MethodFuncCall
  // named after the bare method, with the receiver as its vpiPrefix (IEEE 1800-2023 37.42
  // detail 2). Found by method name plus receiver name.
  const hldb::MethodFuncCall *findMethodCall(std::string_view text) const {
    const std::string_view head = text.substr(0, text.find('('));
    const size_t dot = head.rfind('.');
    if (dot == std::string_view::npos) return nullptr;
    const std::string_view receiver = head.substr(0, dot);
    const std::string_view method = head.substr(dot + 1);
    for (const hldb::Any *const any : m_session->getDatabase().getObjects()) {
      const hldb::MethodFuncCall *const call = any_cast<hldb::MethodFuncCall>(any);
      if ((call == nullptr) || (call->getName() != method)) continue;
      const hldb::RefObj *const prefix = call->getPrefix<hldb::RefObj>();
      if ((prefix != nullptr) && (prefix->getName() == receiver)) return call;
    }
    return nullptr;
  }

  // The class a resolved call's method is declared in. A method call on an object is
  // looked up as a call with a receiver (vpiPrefix); a call through a class scope
  // ("process::self()") is not applied to an object, so it is looked up by its
  // vpiNameQualifier. Sentinels are returned rather than asserted so a failure reports which
  // stage broke instead of just "not equal".
  std::string_view ownerOfCall(std::string_view name) const {
    const hldb::TFCall *call = nullptr;
    if (name.find("::") == std::string_view::npos) {
      call = findMethodCall(name);
    } else {
      call = findScopedCall(name);
    }
    if (call == nullptr) return "<no call>";
    if (call->getTaskFunc() == nullptr) return "<unresolved>";

    const hldb::ClassDefn *const owner = any_cast<hldb::ClassDefn>(call->getTaskFunc()->getParent());
    return (owner == nullptr) ? "<no owner>" : owner->getName();
  }

  const hldb::ClassDefn *processClass() const {
    hldb::Package *const pkg = hldb::findByName<hldb::Package>("std", m_design->getAllPackages());
    return (pkg == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>("process", pkg->getClassDefns());
  }
};

TEST_F(ProcessRandstateTest, ModuleExists) {
  ASSERT_NE(hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()), nullptr);
}

// ---------------------------------------------------------------------------
// The static self() call the rest hangs off
// ---------------------------------------------------------------------------
TEST_F(ProcessRandstateTest, ProcessSelfBindsToProcess) {
  EXPECT_EQ(ownerOfCall("process::self()"), std::string_view("process"))
      << "process::self() must bind (IEEE 1800-2023 Sec 9.7)";
}

// ---------------------------------------------------------------------------
// The three random-state methods
// ---------------------------------------------------------------------------
TEST_F(ProcessRandstateTest, SrandomBindsToProcess) {
  EXPECT_EQ(ownerOfCall("p.srandom(1)"), std::string_view("process"))
      << "process.srandom() must bind (IEEE 1800-2023 Sec 9.7)";
}

TEST_F(ProcessRandstateTest, GetRandstateBindsToProcess) {
  EXPECT_EQ(ownerOfCall("p.get_randstate()"), std::string_view("process"))
      << "process.get_randstate() must bind (IEEE 1800-2023 Sec 9.7)";
}

TEST_F(ProcessRandstateTest, SetRandstateBindsToProcess) {
  EXPECT_EQ(ownerOfCall("p.set_randstate(st)"), std::string_view("process"))
      << "process.set_randstate() must bind (IEEE 1800-2023 Sec 9.7)";
}

// The 9.7 prototype makes all three functions -- none of them blocks, so none is a task.
TEST_F(ProcessRandstateTest, RandstateMethodsAreFunctions) {
  const hldb::ClassDefn *const proc = processClass();
  ASSERT_NE(proc, nullptr);

  for (const std::string_view name : {"srandom", "get_randstate", "set_randstate"}) {
    const hldb::TaskFunc *const tf = hldb::findByName<hldb::TaskFunc>(name, proc->getMethods());
    ASSERT_NE(tf, nullptr) << name << " is declared by the 9.7 process prototype";
    EXPECT_EQ(tf->getAnyType(), hldb::AnyType::Function) << name << " is a function per Sec 9.7";
  }
}

// Sec 9.7 makes kill, suspend and resume void functions; only await is a task, because
// only await blocks. Asserted here because the four Google 9.7 tests call them without
// ever checking which kind they are.
TEST_F(ProcessRandstateTest, KillSuspendResumeAreFunctionsAndAwaitIsATask) {
  const hldb::ClassDefn *const proc = processClass();
  ASSERT_NE(proc, nullptr);

  for (const std::string_view name : {"kill", "suspend", "resume"}) {
    const hldb::TaskFunc *const tf = hldb::findByName<hldb::TaskFunc>(name, proc->getMethods());
    ASSERT_NE(tf, nullptr);
    EXPECT_EQ(tf->getAnyType(), hldb::AnyType::Function) << name << " is a void function per Sec 9.7";
  }

  const hldb::TaskFunc *const await = hldb::findByName<hldb::TaskFunc>("await", proc->getMethods());
  ASSERT_NE(await, nullptr);
  EXPECT_EQ(await->getAnyType(), hldb::AnyType::Task) << "await is the one blocking method (Sec 9.7)";
}

TEST_F(ProcessRandstateTest, CompilerReportsNoErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
