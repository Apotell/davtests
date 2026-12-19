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

// IEEE 1800-2023 Sec 24.3 (p.776): "It shall be legal for hierarchical references to extend from one program
// scope to another program scope. However, anonymous programs shall not contain hierarchical references to
// other program scopes." Sec 26.2 (p.808) forbids it in a package as well: "Items within packages shall not
// have hierarchical references to identifiers except those created within the package or made visible by
// import of another package." So other.value (line 31), in a function of an anonymous program of package
// pkg, is an error. Nothing named other is declared in or imported into pkg, so other.value can only be a
// hierarchical reference; this does not depend on elaboration. The same holds in a method of a class of an
// anonymous program (line 40). A path whose first element is a variable is a member select, not a
// hierarchical reference: b.value (line 47), b being a class handle argument, is legal. A subroutine call
// through another program (callee.f(), line 60; callee.t(), line 63) is a hierarchical reference to it too
// (Sec 23.8, 23.6), and a leading $root (Sec 23.3.1) does not change what the path names (lines 66, 69).
// Source: tests/Google/chapter-24/24.6--anonymous_program_err_hier_ref.sv
//   24  program other;
//   25    int value;
//   26  endprogram
//   27
//   28  package pkg;
//   29    program;
//   30      function int peek();
//   31        return other.value;  // ERR: hierarchical reference to another program scope
//   32      endfunction
//   33    endprogram
//   34  endpackage
//   35
//   36  package pkg2;
//   37    program;
//   38      class reader;
//   39        function int get();
//   40          return other.value;  // ERR: a method of a class of an anonymous program, same rule
//   41        endfunction
//   42      endclass
//   43      class box;
//   44        int value;
//   45      endclass
//   46      function int unbox(box b);
//   47        return b.value;  // Legal: b is a class handle, b.value a member select
//   48      endfunction
//   49    endprogram
//   50  endpackage
//   51
//   52  program callee;
//   53    function int f(); return 1; endfunction
//   54    task t(); endtask
//   55  endprogram
//   56
//   57  package pkg3;
//   58    program;
//   59      function int call_f();
//   60        return callee.f();  // ERR: call into another program scope
//   61      endfunction
//   62      task call_t();
//   63        callee.t();  // ERR: call into another program scope
//   64      endtask
//   65      function int rooted_call();
//   66        return $root.callee.f();  // ERR: same, through $root
//   67      endfunction
//   68      function int rooted_value();
//   69        return $root.other.value;  // ERR: same, through $root
//   70      endfunction
//   71    endprogram
//   72  endpackage

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/package.h>
#include <hldb/ref_obj.h>
#include <hldb/return_stmt.h>
#include <hldb/variable.h>

#include <gtest/gtest.h>

#include <string_view>

namespace hlc {

class AnonymousProgramErrHierRefTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "24.6--anonymous_program_err_hier_ref.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

// The error is reported on the reference other.value (line 31).
TEST_F(AnonymousProgramErrHierRefTest, HierarchicalReferenceToOtherProgramIsAnError) {
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "other.value", 31, 14), nullptr)
      << "line 31: other.value refers into program other";
}

// The same rule in a method of a class declared in an anonymous program (line 40).
TEST_F(AnonymousProgramErrHierRefTest, HierarchicalReferenceFromClassMethodIsAnError) {
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "other.value", 40, 16), nullptr)
      << "line 40: other.value refers into program other";
}

// A function call through another program (line 60).
TEST_F(AnonymousProgramErrHierRefTest, FunctionCallIntoOtherProgramIsAnError) {
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "callee.f", 60, 14), nullptr)
      << "line 60: callee.f() calls into program callee";
}

// A task call through another program (line 63).
TEST_F(AnonymousProgramErrHierRefTest, TaskCallIntoOtherProgramIsAnError) {
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "callee.t", 63, 7), nullptr)
      << "line 63: callee.t() calls into program callee";
}

// A leading $root names the same program (lines 66 and 69).
TEST_F(AnonymousProgramErrHierRefTest, ReferenceThroughRootIsAnError) {
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "$root.callee.f", 66, 14), nullptr)
      << "line 66: $root.callee.f() calls into program callee";
  EXPECT_NE(findEvent(EventType::CompIllegalHierReference, "$root.other.value", 69, 14), nullptr)
      << "line 69: $root.other.value refers into program other";
}

// b.value (line 47) is a member select through the class handle argument b, not a hierarchical reference:
// its first element is bound to the argument.
TEST_F(AnonymousProgramErrHierRefTest, MemberSelectThroughHandleIsBound) {
  const hldb::Package *const pkg2 = hldb::findByDefName<hldb::Package>("pkg2", m_design->getAllPackages());
  ASSERT_NE(pkg2, nullptr) << "package pkg2 not found";
  const hldb::Function *const unbox = hldb::findByName<hldb::Function>("unbox", pkg2->getTaskFuncs());
  ASSERT_NE(unbox, nullptr) << "24.6: function unbox is in the name space of package pkg2";
  const hldb::ReturnStmt *const ret = any_cast<hldb::ReturnStmt>(unbox->getStmt());
  ASSERT_NE(ret, nullptr) << "unbox has a return statement";
  const hldb::RefObj *const path = any_cast<hldb::RefObj>(ret->getCondition());
  ASSERT_NE(path, nullptr) << "line 47: b.value";
  EXPECT_EQ(path->getStartLine(), 47u);
  ASSERT_NE(path->getPathElems(), nullptr);
  ASSERT_EQ(path->getPathElems()->size(), 2u) << "b.value has two elements";
  const hldb::RefObj *const b = any_cast<hldb::RefObj>(path->getPathElems()->front());
  ASSERT_NE(b, nullptr);
  EXPECT_EQ(b->getName(), std::string_view("b"));
  ASSERT_NE(b->getActual(), nullptr) << "b is bound";
  EXPECT_EQ(b->getActual(), hldb::findByName<hldb::Variable>("b", unbox->getVariables())) << "b is the argument";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
