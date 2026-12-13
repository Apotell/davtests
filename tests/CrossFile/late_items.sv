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

// Compilation-unit items (IEEE 1800-2023 Sec 3.12.1), used from use_late_items.sv. Compiled after
// that file, they are declared later in the compilation unit than their uses there.

typedef logic [3:0] nibble_t;

bit late_b;
