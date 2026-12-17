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

// Source under test: tests/Google/chapter-8/8.6--method-call-user-defn.sv
//
//    8: class C;
//    9:   rand int r;
//   10:   function int f(); return 1; endfunction
//   11:   task t(); endtask
//   12:   function void pre_randomize(); endfunction
//   13: endclass
//   15: module m;
//   16:   C       c = new;
//   17:   int     q[$];
//   18:   string  s;
//   19:   mailbox mb = new;
//   20:   int     x;
//   21:   initial begin
//   22:     x = c.f();
//   23:     c.t();
//   24:     c.pre_randomize();
//   25:     x = q.size();
//   26:     x = s.len();
//   27:     void'(c.randomize());
//   28:     mb.put(1);
//   29:   end
//   30: endmodule
//
// IEEE 1800-2023:
//   - Sec 37.42 (diagram): a method func call and a method task call carry the
//     vpiUserDefn property; detail 2: their vpiPrefix is the object the method
//     is applied to. Detail 11 tells a built-in method call (one with no user
//     declaration behind it) apart from a user-defined one.
//   - Sec 8.6: f and t are methods the user declared in class C.
//   - Sec 18.6.2: pre_randomize is a built-in hook the user may override; C
//     overrides it, so c.pre_randomize() calls the user's declaration.
//   - Built-in methods, defined by the standard rather than declared by the
//     user: size of a queue (Sec 7.10.2), len of a string (Sec 6.16),
//     randomize of a class object (Sec 18.6), put of a mailbox (Sec 15.4).
//
// Checked:
//   - c.f(), c.t() and c.pre_randomize() are method calls bound to C's own
//     methods, and are user-defined.
//   - q.size(), s.len(), c.randomize() and mb.put(1) are method calls that are
//     not user-defined.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/Session.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Database.h>
#include <hldb/Utils.h>
#include <hldb/class_defn.h>
#include <hldb/method_func_call.h>
#include <hldb/method_task_call.h>
#include <hldb/ref_obj.h>
#include <hldb/task_func.h>
#include <hldb/tf_call.h>

#include <string_view>

namespace hlc {

class MethodCallUserDefnTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "8.6--method-call-user-defn.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  // The receiver of a method call (Sec 37.42 detail 2: vpiPrefix), or nullptr when `any` is no method call.
  static const hldb::Any *getMethodCallPrefix(const hldb::Any *any) {
    if (const hldb::MethodFuncCall *const mfc = any_cast<hldb::MethodFuncCall>(any)) return mfc->getPrefix();
    if (const hldb::MethodTaskCall *const mtc = any_cast<hldb::MethodTaskCall>(any)) return mtc->getPrefix();
    return nullptr;
  }

  // The method call of `method` applied to the object named `receiver`, or nullptr.
  static const hldb::TFCall *findMethodCall(std::string_view receiver, std::string_view method) {
    for (const hldb::Any *const any : m_session->getDatabase().getObjects()) {
      const hldb::TFCall *const call = any_cast<hldb::TFCall>(any);
      if ((call == nullptr) || (call->getParent() == nullptr) || (call->getName() != method)) continue;
      const hldb::RefObj *const prefix = any_cast<hldb::RefObj>(getMethodCallPrefix(call));
      if ((prefix != nullptr) && (prefix->getName() == receiver)) return call;
    }
    return nullptr;
  }

  // Checks that the call of `method` on `receiver` is a method call whose vpiUserDefn is `userDefined`.
  static void checkUserDefn(std::string_view receiver, std::string_view method, bool userDefined) {
    const hldb::TFCall *const call = findMethodCall(receiver, method);
    ASSERT_NE(call, nullptr) << "method call " << receiver << "." << method << "() not found";
    if (const hldb::MethodFuncCall *const mfc = any_cast<hldb::MethodFuncCall>(call)) {
      EXPECT_EQ(mfc->getUserDefn(), userDefined) << "37.42: vpiUserDefn of " << receiver << "." << method << "()";
    } else if (const hldb::MethodTaskCall *const mtc = any_cast<hldb::MethodTaskCall>(call)) {
      EXPECT_EQ(mtc->getUserDefn(), userDefined) << "37.42: vpiUserDefn of " << receiver << "." << method << "()";
    } else {
      FAIL() << receiver << "." << method << "() should be a method func call or a method task call";
    }
  }

  // Checks that the call of `method` on c is bound to the method of that name declared in class C.
  static void checkBoundToClassC(std::string_view method) {
    const hldb::TFCall *const call = findMethodCall("c", method);
    ASSERT_NE(call, nullptr) << "method call c." << method << "() not found";
    ASSERT_NE(call->getTaskFunc(), nullptr) << "c." << method << "() should be bound to its method";
    EXPECT_EQ(call->getTaskFunc()->getName(), method);
    const hldb::ClassDefn *const owner = call->getTaskFunc()->getParent<hldb::ClassDefn>();
    ASSERT_NE(owner, nullptr);
    EXPECT_EQ(owner->getDefName(), std::string_view("C")) << "c." << method << "() should call C's own method";
  }
};

TEST_F(MethodCallUserDefnTest, UserFunctionIsUserDefined) {
  checkBoundToClassC("f");
  checkUserDefn("c", "f", true);
}

TEST_F(MethodCallUserDefnTest, UserTaskIsUserDefined) {
  checkBoundToClassC("t");
  checkUserDefn("c", "t", true);
}

TEST_F(MethodCallUserDefnTest, OverriddenPreRandomizeIsUserDefined) {
  checkBoundToClassC("pre_randomize");
  checkUserDefn("c", "pre_randomize", true);
}

TEST_F(MethodCallUserDefnTest, QueueSizeIsBuiltIn) { checkUserDefn("q", "size", false); }

TEST_F(MethodCallUserDefnTest, StringLenIsBuiltIn) { checkUserDefn("s", "len", false); }

TEST_F(MethodCallUserDefnTest, RandomizeIsBuiltIn) { checkUserDefn("c", "randomize", false); }

TEST_F(MethodCallUserDefnTest, MailboxPutIsBuiltIn) { checkUserDefn("mb", "put", false); }

TEST_F(MethodCallUserDefnTest, CompilesWithoutErrors) {
  ASSERT_NE(m_session->getEventListener(), nullptr);
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
