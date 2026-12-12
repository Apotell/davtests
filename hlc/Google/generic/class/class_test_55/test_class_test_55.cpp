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

// Source under test: tests/Google/generic/class/class_test_55.sv
//
//   15: class Packet;
//   16: endclass
//   17:
//   18: class Driver;
//   19:   Packet pNP [*];
//   20:   Packet pNP1 [* ];
//   21:   Packet pNP2 [ *];
//   22:   Packet pNP3 [ * ];
//   23: endclass
//   24:
//   25: module test;
//   26: endmodule
//
// IEEE 1800-2023:
//   - Sec 7.8, 7.8.1, A.2.5: "[*]" is an associative_dimension with a
//     wildcard index type; "*" is a separate token, so the white space around
//     it is insignificant (Sec 5.3) and all four declarations are the same.
//   - Sec 7.8: the element type of an associative array can be any type,
//     here the class type Packet (Sec 8.3); its index type is "*", which names
//     no data type, and the typespec object model (Ch. 37) gives a wildcard
//     index no index typespec.
//   - Sec 3.12.1: both classes are declared in the compilation-unit scope.
//   - Sec 8.9, 8.18: no qualifier is written, so each property is a public
//     instance property.
//
// Checked:
//   - Packet and Driver are user-defined classes of the compilation unit.
//   - Driver has exactly the four properties pNP, pNP1, pNP2, pNP3.
//   - Each is an associative array with no index type (wildcard) whose element
//     type is the class Packet.
//   - Each is a public instance property without an initializer.
//   - The file is legal: it compiles without errors.

#include <hlc/Common/ISession.h>
#include <hlc/Events/EventListener.h>
#include <hlc/Tests/Test.h>

#include <hldb/Utils.h>
#include <hldb/array_typespec.h>
#include <hldb/class_defn.h>
#include <hldb/class_typespec.h>
#include <hldb/design.h>
#include <hldb/ref_typespec.h>
#include <hldb/sv_vpi_user.h>
#include <hldb/unit.h>
#include <hldb/variable.h>

#include <string>
#include <string_view>

namespace hlc {

class ClassTest55Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "class_test_55.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }

 protected:
  static constexpr std::string_view kProperties[] = {"pNP", "pNP1", "pNP2", "pNP3"};

  static const hldb::ClassDefn *getClass(std::string_view name) {
    return (m_unit == nullptr) ? nullptr : hldb::findByDefName<hldb::ClassDefn>(name, m_unit->getClassDefns());
  }

  static const hldb::Variable *getProperty(std::string_view name) {
    const hldb::ClassDefn *const driver = getClass("Driver");
    return (driver == nullptr) ? nullptr : hldb::findByName<hldb::Variable>(name, driver->getVariables());
  }

  static const hldb::ArrayTypespec *getArrayType(std::string_view name) {
    return hldb::getTypespec<hldb::ArrayTypespec>(getProperty(name));
  }
};

TEST_F(ClassTest55Test, ClassesAreInCompilationUnit) {
  for (std::string_view name : {"Packet", "Driver"}) {
    const hldb::ClassDefn *const cls = getClass(name);
    ASSERT_NE(cls, nullptr) << "Sec 3.12.1: class '" << name << "' is declared in the compilation-unit scope";
    EXPECT_EQ(cls->getClassType(), vpiUserDefinedClass);
    EXPECT_EQ(cls->getExtends(), nullptr) << "Sec 8.13: no extends clause";
  }
}

TEST_F(ClassTest55Test, DriverHasFourProperties) {
  const hldb::ClassDefn *const driver = getClass("Driver");
  ASSERT_NE(driver, nullptr);
  ASSERT_NE(driver->getVariables(), nullptr);
  EXPECT_EQ(driver->getVariables()->size(), 4u);
  for (std::string_view name : kProperties) {
    EXPECT_NE(getProperty(name), nullptr) << "property '" << name << "' not found";
  }
}

// Sec 7.8.1: "[*]" (with or without spaces) declares an associative array with a wildcard index.
TEST_F(ClassTest55Test, PropertiesAreWildcardAssociativeArrays) {
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    const hldb::ArrayTypespec *const type = getArrayType(name);
    ASSERT_NE(type, nullptr) << "the property is an array";
    EXPECT_EQ(type->getArrayType(), vpiAssocArray);
    EXPECT_FALSE(type->getPacked()) << "Sec 7.8: an associative array is unpacked";
    EXPECT_EQ(type->getIndexTypespec(), nullptr) << "Sec 7.8.1: the wildcard index '*' names no data type";
  }
}

// Sec 7.8, 8.3: the element type is the class type Packet.
TEST_F(ClassTest55Test, ElementTypeIsPacket) {
  const hldb::ClassDefn *const packet = getClass("Packet");
  ASSERT_NE(packet, nullptr);
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::ArrayTypespec *const type = getArrayType(name);
    ASSERT_NE(type, nullptr);
    const hldb::Typespec *const element = hldb::getElemTypespec(type);
    ASSERT_NE(element, nullptr) << "the array has no element type";
    ASSERT_EQ(element->getAnyType(), hldb::AnyType::ClassTypespec);
    const hldb::ClassTypespec *const ct = static_cast<const hldb::ClassTypespec *>(element);
    EXPECT_EQ(ct->getDefName(), std::string_view("Packet"));
    EXPECT_EQ(ct->getClassDefn(), packet) << "the element type is the class Packet of the compilation unit";
  }
}

TEST_F(ClassTest55Test, PropertiesArePublicInstancePropertiesWithoutInitializer) {
  for (std::string_view name : kProperties) {
    SCOPED_TRACE(std::string(name));
    const hldb::Variable *const property = getProperty(name);
    ASSERT_NE(property, nullptr);
    EXPECT_EQ(property->getVisibility(), vpiPublicVis) << "Sec 8.18: no 'local' or 'protected' qualifier";
    EXPECT_TRUE(property->getAutomatic()) << "Sec 8.9: 'static' is not written, so this is an instance property";
    EXPECT_FALSE(property->getConstantVariable()) << "Sec 8.19: no 'const' qualifier";
    EXPECT_EQ(property->getExpr(), nullptr) << "the declaration has no initializer";
  }
}

TEST_F(ClassTest55Test, CompilesWithoutErrors) {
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
