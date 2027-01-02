// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: pure_constraint_2
:description: pure constraint test
:should_fail_because: pure constraint must be implemented by non-virtual class
:tags: 18.5.2
:type: simulation
*/

virtual class a;
    pure constraint c;
endclass

class a2 extends a;
endclass

// A non-abstract class that inherits the pure constraint through an abstract class does not implement it.
virtual class m_base;
    pure constraint c_via;
endclass
virtual class m_abstract extends m_base;
endclass
class m_leaf extends m_abstract;
endclass

// A pure constraint in a non-abstract class.
class n_plain;
    pure constraint c_plain;
endclass

// A pure constraint and another constraint of the same name in one class.
virtual class d_same;
    rand int x;
    pure constraint d_block;
    constraint d_block { x > 0; }
    pure constraint d_implicit;
    constraint d_implicit;
    pure constraint d_explicit;
    extern constraint d_explicit;
    pure constraint d_external;
endclass
constraint d_same::d_external { x > 0; }

// Legal uses of the initial, extends and final specifiers.
class s_base;
    rand int x;
    constraint s_plain { x > 0; }
    constraint s_plain2 { x > 1; }
    constraint :initial s_initial { x > 2; }
    constraint :final s_final { x > 3; }
    constraint :initial :final s_initial_final { x > 4; }
endclass
class s_legal extends s_base;
    constraint :extends s_plain { x < 90; }
    constraint :extends :final s_plain2 { x < 91; }
    extern constraint :initial s_external;
endclass
constraint :initial s_legal::s_external { x < 92; }

// Illegal uses of the specifiers.
class e_base;
    rand int x;
    constraint e_initial { x > 0; }
    constraint :final e_final { x > 1; }
endclass
class e_derived extends e_base;
    constraint :initial e_initial { x < 90; }
    constraint :extends e_extends { x < 91; }
    constraint e_final { x < 92; }
    constraint :initial :extends e_both { x < 93; }
    extern constraint :initial e_prototype_only;
    extern constraint e_block_only;
endclass
constraint e_derived::e_prototype_only { x < 94; }
constraint :initial e_derived::e_block_only { x < 95; }
virtual class e_abstract;
    pure constraint :final e_pure;
endclass
