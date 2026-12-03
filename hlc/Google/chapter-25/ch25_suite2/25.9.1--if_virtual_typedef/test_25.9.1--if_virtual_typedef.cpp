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

// IEEE 1800-2023 Sec 25.9.1 ('typedef virtual SyncBus VI;' and 'task do_it( VI v );'): VI (line 28)
// names the virtual interface type SyncBus, and the task argument v (line 30) has type VI.
// Source: tests/Google/chapter-25/ch25_suite2/25.9.1--if_virtual_typedef.sv

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/interface.h>
#include <hldb/interface_typespec.h>
#include <hldb/io_decl.h>
#include <hldb/module.h>
#include <hldb/ref_typespec.h>
#include <hldb/task.h>
#include <hldb/typedef.h>
#include <hldb/typedef_typespec.h>

#include <gtest/gtest.h>

namespace hlc {

class IfVirtualTypedefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "25.9.1--if_virtual_typedef.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::Module *getTop() { return hldb::findByDefName<hldb::Module>("top", m_design->getAllModules()); }

  // The interface type a type reference denotes, looking through typedefs.
  static const hldb::InterfaceTypespec *resolveInterfaceType(const hldb::RefTypespec *ref) {
    const hldb::Typespec *ts = (ref == nullptr) ? nullptr : ref->getActual();
    for (int depth = 0; (ts != nullptr) && (depth < 8); ++depth) {
      if (const hldb::InterfaceTypespec *const its = any_cast<hldb::InterfaceTypespec>(ts)) return its;
      const hldb::TypedefTypespec *const tts = any_cast<hldb::TypedefTypespec>(ts);
      if ((tts == nullptr) || (tts->getTypedef() == nullptr) || (tts->getTypedef()->getAlias() == nullptr)) break;
      ts = tts->getTypedef()->getAlias()->getActual();
    }
    return nullptr;
  }

  static void expectVirtualSyncBus(const hldb::InterfaceTypespec *its) {
    ASSERT_NE(its, nullptr) << "should denote an interface type";
    EXPECT_TRUE(its->getVirtual());
    const hldb::Interface *const sync = hldb::findByDefName<hldb::Interface>("SyncBus", m_design->getAllInterfaces());
    ASSERT_NE(sync, nullptr);
    EXPECT_EQ(its->getInterface(), sync);
  }
};

// Line 28: 'typedef virtual SyncBus VI;'
TEST_F(IfVirtualTypedefTest, TypedefIsVirtualInterface) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Typedef *const vi = hldb::findByName<hldb::Typedef>("VI", top->getTypedefs());
  ASSERT_NE(vi, nullptr) << "typedef VI";
  expectVirtualSyncBus(resolveInterfaceType(vi->getAlias()));
}

// Line 30: 'task do_it(VI v);' -- v has the virtual interface type VI.
TEST_F(IfVirtualTypedefTest, TaskArgHasTypedefType) {
  const hldb::Module *const top = getTop();
  ASSERT_NE(top, nullptr);
  const hldb::Task *const task = hldb::findByName<hldb::Task>("do_it", top->getTaskFuncs());
  ASSERT_NE(task, nullptr) << "task do_it";
  const hldb::IODecl *const v = hldb::findByName<hldb::IODecl>("v", task->getIODecls());
  ASSERT_NE(v, nullptr) << "argument v";
  expectVirtualSyncBus(resolveInterfaceType(v->getTypespec()));
}

// The file is legal SystemVerilog, so compilation must not report any error.
TEST_F(IfVirtualTypedefTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  EXPECT_EQ(m_session->getEventListener()->getStats().m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
