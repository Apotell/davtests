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

// Source under test: tests/Google/generic/class/class_test_54.sv
//
//   15: class event_calendar;
//   16:   event birthday;
//   17:   event first_date, anniversary;
//   18:   event revolution[4:0], independence[2:0];
//   19: endclass
//   20:
//   21: module test;
//   22: endmodule
//
// IEEE 1800-2023:
//   - Sec 8.3, A.1.9: a class property is a data_declaration, and "event" is a
//     data_type (Sec 6.17, A.2.2.1). Line 18 declares unpacked arrays of
//     events (Sec 7.4, unpacked_dimension [4:0] and [2:0]).
//   - Sec 3.12.1: the class is declared in the compilation-unit scope.
//   - Sec 8.9: none of the properties is declared static, so each is an
//     instance property.
//   - The named event object model (Ch. 37) represents a scalar event as a
//     named event (vpiNamedEvent) and an array of events as a named event
//     array (vpiNamedEventArray); a scope reaches its scalar events and its
//     event arrays through separate relations.
//
// Checked:
//   - event_calendar is a user-defined class of the compilation unit.
//   - birthday, first_date and anniversary are named events of the class,
//     typed event, instance (not static) properties.
//   - revolution and independence are the class's two named event arrays and
//     neither is a scalar named event or a variable of the class.
//   - Their types are fixed-size unpacked arrays of 5 and 3 events.
//   - The file is legal: it compiles without errors.
//
// Not checked:
//   - The individual elements of the event arrays: they are created by
//     elaboration, not by compiling the declaration.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/ExprEval.h>
#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/design.h>
#include <hldb/event_typespec.h>
#include <hldb/named_event.h>
#include <hldb/named_event_array.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace hlc {

class ClassTest54Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_54.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static const hldb::ClassDefn *getClass() {
    return (m_unit == nullptr) ? nullptr
                               : hldb::findByDefName<hldb::ClassDefn>("event_calendar", m_unit->getClassDefns());
  }
};

TEST_F(ClassTest54Test, ClassIsInCompilationUnit) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr) << "Sec 3.12.1: the class is declared in the compilation-unit scope";
  EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
  EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: no extends clause";
}

// Lines 16-17: one declaration with one name, one with two.
TEST_F(ClassTest54Test, ScalarEventsAreNamedEvents) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  for (std::string_view name : {"birthday", "first_date", "anniversary"}) {
    const hldb::NamedEvent *const event = hldb::findByName<hldb::NamedEvent>(name, cls->getNamedEvents());
    ASSERT_NE(event, nullptr) << "Sec 6.17: 'event " << name << "' declares a named event";
    const hldb::Typespec *const type = hldb::getTypespec(event);
    ASSERT_NE(type, nullptr) << "'" << name << "' has no type";
    EXPECT_EQ(type->getAnyType(), hldb::AnyType::EventTypespec) << "'" << name << "' is declared event";
    EXPECT_TRUE(event->getAutomatic()) << "Sec 8.9: 'static' is not written, so '" << name
                                       << "' is an instance property";
  }
}

// Line 18: "event revolution[4:0], independence[2:0];" declares two unpacked arrays of events.
TEST_F(ClassTest54Test, EventArraysAreNamedEventArrays) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  ASSERT_NE(cls->getNamedEventArrays(), nullptr);
  EXPECT_EQ(cls->getNamedEventArrays()->size(), 2u);
  for (std::string_view name : {"revolution", "independence"}) {
    EXPECT_NE(hldb::findByName<hldb::NamedEventArray>(name, cls->getNamedEventArrays()), nullptr)
        << "'" << name << "' is an array of events";
    EXPECT_EQ(hldb::findByName<hldb::NamedEvent>(name, cls->getNamedEvents()), nullptr)
        << "'" << name << "' is an array, not a scalar named event";
    EXPECT_EQ(hldb::findByName<hldb::Variable>(name, cls->getVariables()), nullptr)
        << "'" << name << "' is an array of events, not a variable of another type";
  }
}

// Line 18: each array's type is a fixed-size unpacked array of events, of 5 and 3 elements
// (Sec 7.4.1, 37.27: the named event array's range comes from its typespec).
TEST_F(ClassTest54Test, EventArrayTypesAreStaticArraysOfEvents) {
  const hldb::ClassDefn *const cls = getClass();
  ASSERT_NE(cls, nullptr);
  const std::pair<std::string_view, uint64_t> arrays[] = {{"revolution", 5u}, {"independence", 3u}};
  for (const auto &[name, size] : arrays) {
    const hldb::NamedEventArray *const array =
        hldb::findByName<hldb::NamedEventArray>(name, cls->getNamedEventArrays());
    ASSERT_NE(array, nullptr) << "'" << name << "' is not a named event array";
    EXPECT_TRUE(array->getAutomatic()) << "Sec 8.9: '" << name << "' is an instance property";
    const hldb::Typespec *const type = hldb::getTypespec(array);
    ASSERT_NE(type, nullptr) << "'" << name << "' has no type";
    ASSERT_EQ(type->getAnyType(), hldb::AnyType::ArrayTypespec) << "'" << name << "' is an unpacked array";
    const hldb::ArrayTypespec *const arrayType = static_cast<const hldb::ArrayTypespec *>(type);
    EXPECT_EQ(arrayType->getArrayType(), vpiStaticArray) << "'" << name << "' has a fixed size";
    ASSERT_NE(arrayType->getRange(), nullptr) << "'" << name << "' has no range";
    EXPECT_EQ(hldb::getRangeSize(arrayType->getRange()), std::optional<uint64_t>(size)) << "'" << name << "' size";
    const hldb::Typespec *const elemType = hldb::getTypespec(arrayType->getElemTypespec());
    ASSERT_NE(elemType, nullptr) << "'" << name << "' has no element type";
    EXPECT_EQ(elemType->getAnyType(), hldb::AnyType::EventTypespec) << "'" << name << "' is an array of events";
  }
}

TEST_F(ClassTest54Test, CompilesWithoutErrors) {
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
