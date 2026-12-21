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

// The walks over a compiled design agree with the walks through the VPI interface: VpiListener
// makes the same callbacks as Listener (every object reached through every relation, entered and
// left, with the relation it was reached through, and every collection), and VpiVisitor visits
// the same objects and collections as Visitor (each object once, from its owner), in the same
// order.
//
// The design is a small UVM testbench with the UVM library (classes, packages, macros), compiled
// with -nobuiltin: vpi_scan does not return objects marked built-in (hldb::Any::isInBuiltIn(),
// declarations the compiler provides itself), while the model walks reach them, so a design with
// built-ins would differ in exactly those objects.

#include <hlc/Common/ISession.h>
#include <hlc/Tests/Test.h>

#include <hldb/Database.h>
#include <hldb/Listener.h>
#include <hldb/Visitor.h>
#include <hldb/VpiListener.h>
#include <hldb/VpiVisitor.h>
#include <hldb/any.h>
#include <hldb/any_type.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace hlc {
namespace {
std::string describe(const char *phase, const hldb::Any *object, uint32_t vpiRelation) {
  return std::string(phase)
      .append(" ")
      .append(hldb::AnyTypeName(object->getAnyType()))
      .append(" #")
      .append(std::to_string(object->getAnyId()))
      .append(" via ")
      .append(std::to_string(vpiRelation));
}

std::string describeCollection(const char *phase, const hldb::Any *object, hldb::AnyType type, uint32_t vpiRelation) {
  return std::string(phase)
      .append(" ")
      .append(hldb::AnyTypeName(type))
      .append("Collection of #")
      .append(std::to_string(object->getAnyId()))
      .append(" via ")
      .append(std::to_string(vpiRelation));
}

// Empty when both sequences are equal, else where they first differ. The sequences hold hundreds
// of thousands of entries: printing them whole on a failure would be of no use.
std::string firstDifference(const std::vector<std::string> &expected, const std::vector<std::string> &actual) {
  const size_t count = std::min(expected.size(), actual.size());
  size_t index = 0;
  while ((index < count) && (expected[index] == actual[index])) ++index;
  if ((index == count) && (expected.size() == actual.size())) return {};

  std::string text = "sizes " + std::to_string(expected.size()) + " (model) vs " + std::to_string(actual.size()) +
                     " (VPI); first difference at " + std::to_string(index) + ":";
  const size_t first = (index > 3) ? (index - 3) : 0;
  for (size_t i = first; i < index + 4; ++i) {
    text.append("\n  [").append(std::to_string(i)).append("] ");
    text.append((i < expected.size()) ? expected[i] : std::string("<end>"));
    text.append("  |  ");
    text.append((i < actual.size()) ? actual[i] : std::string("<end>"));
  }
  return text;
}

class RecordingListener final : public hldb::Listener {
 public:
  RecordingListener() { m_collectionHooks = true; }
  std::vector<std::string> m_events;

 protected:
  void enterAny(const hldb::Any *object, uint32_t vpiRelation) final {
    m_events.emplace_back(describe("enter", object, vpiRelation));
  }
  void leaveAny(const hldb::Any *object, uint32_t vpiRelation) final {
    m_events.emplace_back(describe("leave", object, vpiRelation));
  }
  void enterCollection(const hldb::Any *object, hldb::AnyType type, const hldb::AnyCollection &,
                       uint32_t vpiRelation) final {
    m_events.emplace_back(describeCollection("enter", object, type, vpiRelation));
  }
  void leaveCollection(const hldb::Any *object, hldb::AnyType type, const hldb::AnyCollection &,
                       uint32_t vpiRelation) final {
    m_events.emplace_back(describeCollection("leave", object, type, vpiRelation));
  }
};

class RecordingVpiListener final : public hldb::VpiListener {
 public:
  RecordingVpiListener() { m_collectionHooks = true; }
  std::vector<std::string> m_events;

 protected:
  void enterAny(const hldb::Any *object, vpiHandle, uint32_t vpiRelation) final {
    m_events.emplace_back(describe("enter", object, vpiRelation));
  }
  void leaveAny(const hldb::Any *object, vpiHandle, uint32_t vpiRelation) final {
    m_events.emplace_back(describe("leave", object, vpiRelation));
  }
  void enterCollection(const hldb::Any *object, hldb::AnyType type, vpiHandle, uint32_t vpiRelation) final {
    m_events.emplace_back(describeCollection("enter", object, type, vpiRelation));
  }
  void leaveCollection(const hldb::Any *object, hldb::AnyType type, vpiHandle, uint32_t vpiRelation) final {
    m_events.emplace_back(describeCollection("leave", object, type, vpiRelation));
  }
};

// Visitor's collection hook has no relation: the visitors record the owner and the element class.
class RecordingVisitor final : public hldb::Visitor {
 public:
  RecordingVisitor() { m_collectionHooks = true; }
  std::vector<std::string> m_events;

 protected:
  void visitAny(const hldb::Any *object) final { m_events.emplace_back(describe("visit", object, 0)); }
  void visitCollection(const hldb::Any *object, hldb::AnyType type, const hldb::AnyCollection &) final {
    m_events.emplace_back(describeCollection("visit", object, type, 0));
  }
};

class RecordingVpiVisitor final : public hldb::VpiVisitor {
 public:
  RecordingVpiVisitor() { m_collectionHooks = true; }
  std::vector<std::string> m_events;

 protected:
  void visitAny(const hldb::Any *object, vpiHandle) final { m_events.emplace_back(describe("visit", object, 0)); }
  void visitCollection(const hldb::Any *object, hldb::AnyType type, vpiHandle, uint32_t) final {
    m_events.emplace_back(describeCollection("visit", object, type, 0));
  }
};
}  // namespace

class VpiWalksUVMTest : public Test {
 protected:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "VpiWalksUVM.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(VpiWalksUVMTest, VpiListenerMakesTheSameCallbacksAsListener) {
  ASSERT_NE(m_design, nullptr);
  const hldb::Database &database = m_session->getDatabase();

  RecordingListener listener;
  listener.listen(database);
  RecordingVpiListener vpiListener;
  vpiListener.listen(database);

  // A design of this size makes far more callbacks than this; fewer means the walk stopped early.
  EXPECT_GT(listener.m_events.size(), 10000u);
  EXPECT_EQ(firstDifference(listener.m_events, vpiListener.m_events), std::string());
  EXPECT_TRUE(vpiListener.getVisited(database) == listener.getVisited(database));
  EXPECT_TRUE(vpiListener.didVisitAll(database) == listener.didVisitAll(database));
}

TEST_F(VpiWalksUVMTest, VpiVisitorVisitsTheSameObjectsAsVisitor) {
  ASSERT_NE(m_design, nullptr);
  const hldb::Database &database = m_session->getDatabase();

  RecordingVisitor visitor;
  visitor.visit(database);
  RecordingVpiVisitor vpiVisitor;
  vpiVisitor.visit(database);

  EXPECT_GT(visitor.m_events.size(), 10000u);
  EXPECT_EQ(firstDifference(visitor.m_events, vpiVisitor.m_events), std::string());
  EXPECT_TRUE(vpiVisitor.getVisited(database) == visitor.getVisited(database));
  EXPECT_TRUE(vpiVisitor.didVisitAll(database) == visitor.didVisitAll(database));
}

// A walk started below the design covers that subtree only, through VPI as in the model.
TEST_F(VpiWalksUVMTest, SubtreeWalksAgree) {
  ASSERT_NE(m_design, nullptr);

  RecordingListener listener;
  listener.listen(m_design);
  RecordingVpiListener vpiListener;
  const vpiHandle handle = NewVpiHandle(m_design);
  ASSERT_NE(handle, nullptr);
  vpiListener.listen(handle);
  vpi_free_object(handle);
  EXPECT_EQ(firstDifference(listener.m_events, vpiListener.m_events), std::string());

  RecordingVisitor visitor;
  visitor.visit(m_design);
  RecordingVpiVisitor vpiVisitor;
  const vpiHandle visitHandle = NewVpiHandle(m_design);
  ASSERT_NE(visitHandle, nullptr);
  vpiVisitor.visit(visitHandle);
  vpi_free_object(visitHandle);
  EXPECT_EQ(firstDifference(visitor.m_events, vpiVisitor.m_events), std::string());
}
}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
