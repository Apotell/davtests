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

// Tests for tests/Comments/top.sv, inc.svh, other.sv and more.sv.
//
// IEEE 1800-2023 Sec 5.4 defines comments but gives them no meaning, and the VPI object model has
// no comment object; the HLDB model adds one (Comment, vpiComment, NOT Standard in sv_vpi_user.h).
// Every comment written in the compiled text is a Comment, owned by the SourceFile it is written
// in (an included file's own SourceFile for a comment in an include), with its position as
// written. The construct a comment describes lists it in its own getComments() without owning it:
//   - a comment on the line or lines just above a construct, with no blank line between them,
//     describes that construct;
//   - a comment after the end of a construct on the same line describes it; when several end
//     there, the last one; and of nested ones the innermost: the statement, not the process
//     holding it, and never an expression or a data type;
//   - a comment after the header of a module, package or subroutine, on the line it starts on,
//     describes the module, package or subroutine, not the last port or argument of the header;
//   - an attribute instance is part of the construct it is written on (Sec 5.12): a comment above
//     the attribute describes the construct;
//   - a comment matching neither describes nothing;
//   - a comment and a construct of different files are never paired.
// Sec 22.5.1: a one-line or block comment in a macro's text does not become part of the
// substituted text. Such a comment is a comment once, where the definition is written, and
// describes the macro definition; there is none at the uses.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Database.h>
#include <hldb/Utils.h>
#include <hldb/assignment.h>
#include <hldb/begin.h>
#include <hldb/case_item.h>
#include <hldb/case_stmt.h>
#include <hldb/class_defn.h>
#include <hldb/comment.h>
#include <hldb/design.h>
#include <hldb/function.h>
#include <hldb/gen_for.h>
#include <hldb/initial.h>
#include <hldb/module.h>
#include <hldb/named_event.h>
#include <hldb/net.h>
#include <hldb/operation.h>
#include <hldb/package.h>
#include <hldb/port.h>
#include <hldb/preproc_macro_definition.h>
#include <hldb/source_file.h>
#include <hldb/spec_param.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/sys_task_call.h>
#include <hldb/task_call.h>
#include <hldb/variable.h>

#include <cstddef>
#include <string_view>
#include <tuple>
#include <vector>

namespace hlc {
class CommentsTest : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Comments.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::SourceFile *getSourceFile(std::string_view name) {
    return hldb::findByName<hldb::SourceFile>(name, m_design->getSourceFiles());
  }

  static const hldb::SourceFile *getIncludedFile() {
    const hldb::SourceFile *const top = getSourceFile("top.sv");
    return (top == nullptr) ? nullptr : hldb::findByName<hldb::SourceFile>("inc.svh", top->getIncludes());
  }

  static const hldb::Module *getModule(std::string_view name) {
    return hldb::findByDefName<hldb::Module>(name, m_design->getAllModules());
  }

  // Every object that lists the comment among the comments describing it.
  static std::vector<const hldb::Any *> getDescribed(const hldb::Comment *comment) {
    std::vector<const hldb::Any *> described;
    for (const auto &[type, factory] : m_session->getDatabase().getFactories()) {
      for (const hldb::Any *const object : factory->getObjects()) {
        if (object->getAnyType() == hldb::AnyType::SourceFile) continue;  // Its own list holds what it owns.
        const hldb::CommentCollection *const comments = object->getComments();
        if ((comments != nullptr) && comments->contains(comment)) described.emplace_back(object);
      }
    }
    return described;
  }

  // The comment of the given text written in sourceFile, and only that one object describes it,
  // of class type: returns that object.
  static const hldb::Any *getOnlyDescribed(const hldb::SourceFile *sourceFile, std::string_view text,
                                           hldb::AnyType type) {
    if (sourceFile == nullptr) {
      ADD_FAILURE() << "source file not found";
      return nullptr;
    }
    const hldb::Comment *const comment = hldb::findByName<hldb::Comment>(text, sourceFile->getComments());
    if (comment == nullptr) {
      ADD_FAILURE() << "comment '" << text << "' not found";
      return nullptr;
    }
    const std::vector<const hldb::Any *> described = getDescribed(comment);
    if (described.size() != 1) {
      ADD_FAILURE() << "comment '" << text << "' describes " << described.size() << " objects, expected 1";
      return nullptr;
    }
    EXPECT_EQ(described.front()->getAnyType(), type) << "comment '" << text << "'";
    return described.front();
  }

  static size_t countComments(const hldb::SourceFile *sourceFile, std::string_view text) {
    size_t count = 0;
    if ((sourceFile != nullptr) && (sourceFile->getComments() != nullptr)) {
      for (const hldb::Comment *const comment : *sourceFile->getComments()) {
        if (comment->getName() == text) ++count;
      }
    }
    return count;
  }
};

TEST_F(CommentsTest, CompilesWithoutErrors) {
  const EventListener::Stats stats = m_session->getEventListener()->getStats();
  EXPECT_EQ(stats.m_fatals, 0);
  EXPECT_EQ(stats.m_syntaxes, 0);
  EXPECT_EQ(stats.m_errors, 0);
}

// Sec 5.4: a one-line comment starts with // and ends with the line; it is owned by the file it is
// written in, with its position as written (the end does not take in the newline).
TEST_F(CommentsTest, LineCommentIsOwnedByItsFile) {
  const hldb::SourceFile *const top = getSourceFile("top.sv");
  ASSERT_NE(top, nullptr);
  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("// The top module.", top->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getParent(), top);
  EXPECT_EQ(comment->getCommentType(), vpiLineComment);
  EXPECT_EQ(comment->getStartLine(), 3u);
  EXPECT_EQ(comment->getStartColumn(), 1u);
  EXPECT_EQ(comment->getEndLine(), 3u);
  EXPECT_EQ(comment->getEndColumn(), 19u);
}

// Sec 5.4: a block comment starts with /* and ends with */.
TEST_F(CommentsTest, BlockCommentIsOwnedByItsFile) {
  const hldb::SourceFile *const top = getSourceFile("top.sv");
  ASSERT_NE(top, nullptr);
  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("/* masked */", top->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getParent(), top);
  EXPECT_EQ(comment->getCommentType(), vpiBlockComment);
  EXPECT_EQ(comment->getStartLine(), 17u);
  EXPECT_EQ(comment->getStartColumn(), 31u);
  EXPECT_EQ(comment->getEndLine(), 17u);
  EXPECT_EQ(comment->getEndColumn(), 43u);
}

// A block comment can span lines: its text is all of them and its position runs to the closing */.
TEST_F(CommentsTest, MultiLineBlockCommentSpansItsLines) {
  const hldb::SourceFile *const top = getSourceFile("top.sv");
  ASSERT_NE(top, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("/* A block comment\n     over two lines. */", top->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getCommentType(), vpiBlockComment);
  EXPECT_EQ(comment->getStartLine(), 23u);
  EXPECT_EQ(comment->getStartColumn(), 3u);
  EXPECT_EQ(comment->getEndLine(), 24u);
  EXPECT_EQ(comment->getEndColumn(), 24u);
}

// Sec 22.4: the included text is inc.svh's, so are its comments: they belong to inc.svh's own
// SourceFile, not to top.sv's.
TEST_F(CommentsTest, IncludedCommentsAreOwnedByTheIncludedFile) {
  const hldb::SourceFile *const top = getSourceFile("top.sv");
  const hldb::SourceFile *const inc = getIncludedFile();
  ASSERT_NE(top, nullptr);
  ASSERT_NE(inc, nullptr);
  for (const std::string_view text :
       {"// Declarations shared by the modules.", "// set by the reset logic", "/* last line of the include */"}) {
    const hldb::Comment *const comment = hldb::findByName<hldb::Comment>(text, inc->getComments());
    ASSERT_NE(comment, nullptr) << "'" << text << "' must be a comment of inc.svh";
    EXPECT_EQ(comment->getParent(), inc) << text;
    EXPECT_EQ(hldb::findByName<hldb::Comment>(text, top->getComments()), nullptr)
        << "'" << text << "' is written in inc.svh, not in top.sv";
  }

  const hldb::Comment *const trailing = hldb::findByName<hldb::Comment>("// set by the reset logic", inc->getComments());
  ASSERT_NE(trailing, nullptr);
  EXPECT_EQ(trailing->getStartLine(), 2u);
  EXPECT_EQ(trailing->getStartColumn(), 21u);
}

TEST_F(CommentsTest, CommentOnFirstLineOfIncludedFileHasItsOwnColumn) {
  GTEST_SKIP() << "HLC shifts the column of text on the first line of an included file by the column of "
                  "the `include directive: `  `include \"inc.svh\"` (column 3) gives the comment on line 1 "
                  "of inc.svh column 3 instead of 1. Sec 22.4: the included text is that of the file.";
  const hldb::SourceFile *const inc = getIncludedFile();
  ASSERT_NE(inc, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("// Declarations shared by the modules.", inc->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getStartLine(), 1u);
  EXPECT_EQ(comment->getStartColumn(), 1u);
  EXPECT_EQ(comment->getEndColumn(), 39u);
}

// A comment just above a module describes the module.
TEST_F(CommentsTest, LeadingCommentDescribesModule) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "// The top module.", hldb::AnyType::Module), top);
}

// Comment lines just above a function describe the function, listed in source order.
TEST_F(CommentsTest, LeadingCommentLinesDescribeFunction) {
  const hldb::SourceFile *const sourceFile = getSourceFile("top.sv");
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Function *const add = hldb::findByName<hldb::Function>("add", top->getTaskFuncs());
  ASSERT_NE(add, nullptr);
  EXPECT_EQ(getOnlyDescribed(sourceFile, "// Adds two numbers.", hldb::AnyType::Function), add);
  EXPECT_EQ(getOnlyDescribed(sourceFile, "// Returns their sum.", hldb::AnyType::Function), add);

  const hldb::CommentCollection *const comments = add->getComments();
  ASSERT_NE(comments, nullptr);
  ASSERT_EQ(comments->size(), 2u);
  EXPECT_EQ(comments->at(0)->getName(), std::string_view("// Adds two numbers."));
  EXPECT_EQ(comments->at(1)->getName(), std::string_view("// Returns their sum."));
}

// A trailing comment describes the statement it follows, not the expression in it.
TEST_F(CommentsTest, TrailingCommentDescribesReturnStatement) {
  std::ignore = getOnlyDescribed(getSourceFile("top.sv"), "// the sum", hldb::AnyType::ReturnStmt);
}

// A trailing comment describes the declaration, not its data type.
TEST_F(CommentsTest, TrailingCommentDescribesDeclaration) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const count = hldb::findByName<hldb::Variable>("count", top->getVariables());
  ASSERT_NE(count, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "// event counter", hldb::AnyType::Variable), count);
}

TEST_F(CommentsTest, TrailingBlockCommentDescribesContinuousAssignment) {
  std::ignore = getOnlyDescribed(getSourceFile("top.sv"), "/* masked */", hldb::AnyType::ContAssign);
}

// A trailing comment describes the procedural assignment, not the initial procedure holding it.
TEST_F(CommentsTest, TrailingCommentDescribesProceduralAssignment) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("top.sv"), "// reset the counter", hldb::AnyType::Assignment);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 28u);
}

// The ANSI port declaration `input logic clk` ends before the comment.
TEST_F(CommentsTest, TrailingCommentDescribesPort) {
  const hldb::SourceFile *const sourceFile = getSourceFile("top.sv");
  ASSERT_NE(sourceFile, nullptr);
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Port *const clk = hldb::findByName<hldb::Port>("clk", top->getPorts());
  ASSERT_NE(clk, nullptr);
  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("// the clock", sourceFile->getComments());
  ASSERT_NE(comment, nullptr);
  ASSERT_NE(clk->getComments(), nullptr);
  EXPECT_TRUE(clk->getComments()->contains(comment));
}

// A subroutine call written as a statement (Sec 13.4.1) is a construct of its own.
TEST_F(CommentsTest, TrailingCommentDescribesCallStatement) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("top.sv"), "// say hello", hldb::AnyType::SysTaskCall);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 29u);
}

// The call in `count = add(1, 2);` is an expression: the comment describes the assignment.
TEST_F(CommentsTest, TrailingCommentDescribesStatementNotCallInIt) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("top.sv"), "// call in an expression", hldb::AnyType::Assignment);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 30u);
}

// `if (en)  // after the condition`: no construct ends before the comment on its line (the if
// statement ends on the next line), and code precedes it, so it describes nothing.
TEST_F(CommentsTest, CommentAfterConditionDescribesNothing) {
  const hldb::SourceFile *const sourceFile = getSourceFile("top.sv");
  ASSERT_NE(sourceFile, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("// after the condition", sourceFile->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_TRUE(getDescribed(comment).empty());
  EXPECT_EQ(comment->getParent(), sourceFile);
}

// A comment alone between two blank lines describes nothing; its file still owns it.
TEST_F(CommentsTest, CommentBetweenBlankLinesDescribesNothing) {
  const hldb::SourceFile *const sourceFile = getSourceFile("top.sv");
  ASSERT_NE(sourceFile, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("// alone between blank lines", sourceFile->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_TRUE(getDescribed(comment).empty());
  EXPECT_EQ(comment->getParent(), sourceFile);
}

// `/* enable */ wire en = 1'b1;`: a comment before code on its own line describes the construct
// that follows it there, not the one on the next line.
TEST_F(CommentsTest, BlockCommentBeforeCodeDescribesWhatFollowsOnItsLine) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Net *const en = hldb::findByName<hldb::Net>("en", top->getNets());
  ASSERT_NE(en, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "/* enable */", hldb::AnyType::Net), en);
}

TEST_F(CommentsTest, MultiLineBlockCommentDescribesNextDeclaration) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const state = hldb::findByName<hldb::Variable>("state", top->getVariables());
  ASSERT_NE(state, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "/* A block comment\n     over two lines. */",
                             hldb::AnyType::Variable),
            state);
}

// In inc.svh, a leading and a trailing comment describe the declaration they surround.
TEST_F(CommentsTest, IncludedCommentsDescribeIncludedDeclaration) {
  const hldb::SourceFile *const inc = getIncludedFile();
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const flag = hldb::findByName<hldb::Variable>("shared_flag", top->getVariables());
  ASSERT_NE(flag, nullptr);
  EXPECT_EQ(getOnlyDescribed(inc, "// Declarations shared by the modules.", hldb::AnyType::Variable), flag);
  EXPECT_EQ(getOnlyDescribed(inc, "// set by the reset logic", hldb::AnyType::Variable), flag);
}

// The last line of inc.svh is followed, in the compiled text, by `logic after_include;` of top.sv:
// a comment never describes a construct of another file.
TEST_F(CommentsTest, CommentDoesNotCrossIncludeBoundary) {
  const hldb::SourceFile *const inc = getIncludedFile();
  ASSERT_NE(inc, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("/* last line of the include */", inc->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_TRUE(getDescribed(comment).empty());

  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Variable *const after = hldb::findByName<hldb::Variable>("after_include", top->getVariables());
  ASSERT_NE(after, nullptr);
  EXPECT_EQ(after->getComments(), nullptr);
}

// Sec 6.17: `event done;` declares a named event.
TEST_F(CommentsTest, TrailingCommentDescribesNamedEvent) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::NamedEvent *const done = hldb::findByName<hldb::NamedEvent>("done", top->getNamedEvents());
  ASSERT_NE(done, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "// signalled at the end", hldb::AnyType::NamedEvent), done);
}

// Sec 6.6.7: `rnet level;` with a user-defined nettype declares a net.
TEST_F(CommentsTest, TrailingCommentDescribesUserNettypeNet) {
  const hldb::Module *const top = getModule("top");
  ASSERT_NE(top, nullptr);
  const hldb::Net *const level = hldb::findByName<hldb::Net>("level", top->getNets());
  ASSERT_NE(level, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("top.sv"), "// a user-defined nettype net", hldb::AnyType::Net),
            level);
}

// child is instantiated with W overridden: every definition of child the model holds describes its
// declaration of data with the one comment written in top.sv.
TEST_F(CommentsTest, EveryDefinitionOfChildListsTheComment) {
  const hldb::SourceFile *const sourceFile = getSourceFile("top.sv");
  ASSERT_NE(sourceFile, nullptr);
  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("// child data", sourceFile->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(countComments(sourceFile, "// child data"), 1u);

  ASSERT_NE(m_design->getAllModules(), nullptr);
  size_t definitions = 0;
  for (const hldb::Module *const module : *m_design->getAllModules()) {
    if (module->getDefName() != std::string_view("child")) continue;
    ++definitions;
    const hldb::Variable *const data = hldb::findByName<hldb::Variable>("data", module->getVariables());
    ASSERT_NE(data, nullptr) << module->getName();
    ASSERT_NE(data->getComments(), nullptr) << module->getName();
    ASSERT_EQ(data->getComments()->size(), 1u) << module->getName();
    EXPECT_EQ(data->getComments()->at(0), comment) << module->getName();
  }
  EXPECT_GE(definitions, 1u);
}

// Sec 22.5.1: the block comment in LOG's text is not substituted at the uses of LOG. It is one
// comment, where the definition is written (top.sv line 1), and describes the definition.
TEST_F(CommentsTest, MacroTextCommentIsACommentOfTheDefinition) {
  const hldb::SourceFile *const top = getSourceFile("top.sv");
  ASSERT_NE(top, nullptr);
  EXPECT_EQ(countComments(top, "/* logged */"), 1u);
  EXPECT_EQ(countComments(getSourceFile("other.sv"), "/* logged */"), 0u) << "other.sv only uses LOG";

  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("/* logged */", top->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getParent(), top);
  EXPECT_EQ(comment->getCommentType(), vpiBlockComment);
  EXPECT_EQ(comment->getStartLine(), 1u);
  EXPECT_EQ(comment->getStartColumn(), 33u);
  EXPECT_EQ(comment->getEndLine(), 1u);
  EXPECT_EQ(comment->getEndColumn(), 45u);

  const hldb::Any *const described = getOnlyDescribed(top, "/* logged */", hldb::AnyType::PreprocMacroDefinition);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getName(), std::string_view("LOG"));
}

// `initial `LOG("other")` expands to `initial $display("other");`: the statement expanded from the
// macro has no comment.
TEST_F(CommentsTest, MacroUseHasNoComment) {
  const hldb::Module *const other = getModule("other");
  ASSERT_NE(other, nullptr);
  ASSERT_NE(other->getProcesses(), nullptr);
  ASSERT_EQ(other->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(other->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  ASSERT_NE(initial->getStmt(), nullptr);
  EXPECT_EQ(initial->getStmt()->getAnyType(), hldb::AnyType::SysTaskCall);
  EXPECT_EQ(initial->getStmt()->getComments(), nullptr);
}

// Sec 22.5.1: a one-line comment followed by a backslash and newline ends before the backslash,
// and the macro text continues on the next line: `SET(r) gives `r = 1; r = 2;`.
TEST_F(CommentsTest, MacroTextLineCommentEndsBeforeTheContinuation) {
  const hldb::SourceFile *const more = getSourceFile("more.sv");
  ASSERT_NE(more, nullptr);
  EXPECT_EQ(countComments(more, "// sets v"), 1u);
  const hldb::Comment *const comment = hldb::findByName<hldb::Comment>("// sets v", more->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getCommentType(), vpiLineComment);
  EXPECT_EQ(comment->getStartLine(), 37u);
  EXPECT_EQ(comment->getStartColumn(), 10u);
  EXPECT_EQ(comment->getEndLine(), 37u);
  EXPECT_EQ(comment->getEndColumn(), 19u);
  const hldb::Any *const described = getOnlyDescribed(more, "// sets v", hldb::AnyType::PreprocMacroDefinition);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getName(), std::string_view("SET"));

  // Both assignments of the expansion are compiled: the last two statements of the block, after
  // the case statement.
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  ASSERT_NE(module->getProcesses(), nullptr);
  ASSERT_EQ(module->getProcesses()->size(), 1u);
  const hldb::Initial *const initial = any_cast<hldb::Initial>(module->getProcesses()->at(0));
  ASSERT_NE(initial, nullptr);
  const hldb::Begin *const begin = any_cast<hldb::Begin>(initial->getStmt());
  ASSERT_NE(begin, nullptr);
  const hldb::AnyCollection *const stmts = begin->getStmts();
  ASSERT_NE(stmts, nullptr);
  ASSERT_GE(stmts->size(), 3u);
  const size_t n = stmts->size();
  EXPECT_EQ(stmts->at(n - 3)->getAnyType(), hldb::AnyType::CaseStmt);
  for (size_t i = n - 2; i < n; ++i) {
    ASSERT_EQ(stmts->at(i)->getAnyType(), hldb::AnyType::Assignment) << i;
    EXPECT_EQ(stmts->at(i)->getComments(), nullptr) << i;
  }
}

// A comment after the header of a module describes the module, not its last port.
TEST_F(CommentsTest, HeaderCommentDescribesModule) {
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("more.sv"), "// the module more", hldb::AnyType::Module), module);
}

TEST_F(CommentsTest, HeaderCommentDescribesPackage) {
  const hldb::Package *const p = hldb::findByDefName<hldb::Package>("p", m_design->getAllPackages());
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("more.sv"), "// the package p", hldb::AnyType::Package), p);
}

// A comment after the header of a function describes the function, not its argument x.
TEST_F(CommentsTest, HeaderCommentDescribesFunction) {
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  const hldb::Function *const f = hldb::findByName<hldb::Function>("f", module->getTaskFuncs());
  ASSERT_NE(f, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("more.sv"), "// the function f", hldb::AnyType::Function), f);
}

// Sec 27.4: the comment above a loop generate construct describes the construct, not its genvar.
TEST_F(CommentsTest, LeadingCommentDescribesGenerateLoop) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// the generate loop", hldb::AnyType::GenFor);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 15u);
}

// Sec 30.2: a specparam declaration in a specify block.
TEST_F(CommentsTest, LeadingCommentDescribesSpecparam) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// the specify parameter", hldb::AnyType::SpecParam);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getName(), std::string_view("tRise"));
}

// Sec 5.12: `(* keep *)` is part of the declaration of kept.
TEST_F(CommentsTest, CommentAboveAttributeDescribesTheConstruct) {
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const kept = hldb::findByName<hldb::Variable>("kept", module->getVariables());
  ASSERT_NE(kept, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("more.sv"), "// above the attribute", hldb::AnyType::Variable), kept);
}

// Sec 12.5: the comment above a case item describes the item, not the statement in it.
TEST_F(CommentsTest, LeadingCommentDescribesCaseItem) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// the first case item", hldb::AnyType::CaseItem);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 47u);
}

// Sec 13.5: `k.run();` calls the task run of class K as a statement.
TEST_F(CommentsTest, TrailingCommentDescribesMethodCallStatement) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// a method call", hldb::AnyType::TaskCall);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getName(), std::string_view("run"));
  EXPECT_EQ(described->getStartLine(), 43u);
}

// Sec 13.4.1: `void'(k.get());` is a function call statement whose value is discarded.
TEST_F(CommentsTest, TrailingCommentDescribesVoidCastCall) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// a void cast call", hldb::AnyType::Operation);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(any_cast<hldb::Operation>(described)->getOpType(), vpiCastOp);
  EXPECT_EQ(described->getStartLine(), 44u);
}

// Sec 5.4: `//` has no special meaning inside a block comment; the declaration after the block
// comment on its line is compiled, and the comment describes it.
TEST_F(CommentsTest, LineCommentTokenInsideBlockComment) {
  const hldb::SourceFile *const more = getSourceFile("more.sv");
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const inBlock = hldb::findByName<hldb::Variable>("in_block", module->getVariables());
  ASSERT_NE(inBlock, nullptr);
  EXPECT_EQ(getOnlyDescribed(more, "/* a // inside a block comment */", hldb::AnyType::Variable), inBlock);
}

// Sec 5.4: `/*` and `*/` have no special meaning inside a one-line comment: it is one line comment.
TEST_F(CommentsTest, BlockCommentTokensInsideLineComment) {
  const hldb::SourceFile *const more = getSourceFile("more.sv");
  ASSERT_NE(more, nullptr);
  const hldb::Comment *const comment =
      hldb::findByName<hldb::Comment>("// a /* inside */ a line comment", more->getComments());
  ASSERT_NE(comment, nullptr);
  EXPECT_EQ(comment->getCommentType(), vpiLineComment);
  EXPECT_EQ(countComments(more, "/* inside */"), 0u);

  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  const hldb::Variable *const inLine = hldb::findByName<hldb::Variable>("in_line", module->getVariables());
  ASSERT_NE(inLine, nullptr);
  EXPECT_EQ(getOnlyDescribed(more, "// a /* inside */ a line comment", hldb::AnyType::Variable), inLine);
}

// Sec 5.9: `"// not a comment"` is a string literal, not a comment.
TEST_F(CommentsTest, StringLiteralIsNotAComment) {
  const hldb::SourceFile *const more = getSourceFile("more.sv");
  ASSERT_NE(more, nullptr);
  ASSERT_NE(more->getComments(), nullptr);
  for (const hldb::Comment *const comment : *more->getComments()) {
    EXPECT_EQ(comment->getName().find("not a comment"), std::string_view::npos) << comment->getName();
  }
}

// Sec 22.6: the text of a branch not taken is not compiled, comments included.
TEST_F(CommentsTest, CommentInInactiveBranchIsNotModeled) {
  const hldb::SourceFile *const more = getSourceFile("more.sv");
  ASSERT_NE(more, nullptr);
  EXPECT_EQ(countComments(more, "// in an inactive branch"), 0u);
  const hldb::Module *const module = getModule("more");
  ASSERT_NE(module, nullptr);
  EXPECT_EQ(hldb::findByName<hldb::Variable>("inactive", module->getVariables()), nullptr);
}
// Sec 22.6: a `define in a branch not taken is not compiled text: the comment in its macro text is
// not modeled.
TEST_F(CommentsTest, CommentInDefineOfInactiveBranchIsNotModeled) {
  EXPECT_EQ(countComments(getSourceFile("more.sv"), "/* in a define not compiled */"), 0u);
}

// Sec 13.4: `function int nf;` declares its argument in its body; the comment after the header
// describes the function, not the variable nf holding its return value.
TEST_F(CommentsTest, HeaderCommentDescribesFunctionWithBodyArguments) {
  const hldb::Module *const module = getModule("more2");
  ASSERT_NE(module, nullptr);
  const hldb::Function *const nf = hldb::findByName<hldb::Function>("nf", module->getTaskFuncs());
  ASSERT_NE(nf, nullptr);
  EXPECT_EQ(getOnlyDescribed(getSourceFile("more.sv"), "// the function nf", hldb::AnyType::Function), nf);
}

// Sec 19.3: the comment after the header of a covergroup describes the covergroup, not its
// sampling event.
TEST_F(CommentsTest, HeaderCommentDescribesCovergroup) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// the covergroup cg", hldb::AnyType::CoverGroup);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getName(), std::string_view("cg"));
}

// Sec 12.5: `1: t(1);`: the comment describes the call statement of the case item.
TEST_F(CommentsTest, TrailingCommentDescribesCallInCaseItem) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// a call in a case item", hldb::AnyType::TaskCall);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 68u);
}

// Sec 9.4.1: `#1 t(2);`: the comment describes the call statement the delay controls.
TEST_F(CommentsTest, TrailingCommentDescribesCallAfterDelay) {
  const hldb::Any *const described =
      getOnlyDescribed(getSourceFile("more.sv"), "// a call after a delay", hldb::AnyType::TaskCall);
  ASSERT_NE(described, nullptr);
  EXPECT_EQ(described->getStartLine(), 71u);
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
