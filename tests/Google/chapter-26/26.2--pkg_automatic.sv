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

/*
:name: pkg_automatic
:description: an automatic package, a package without a lifetime and an explicitly static package each declare a function without an explicit lifetime
:tags: 26.2 6.21
*/

package automatic p;
  function int f(int a);
    int t;
    t = a;
    return t;
  endfunction
endpackage

package q;
  function int g(int a);
    return a;
  endfunction
endpackage

package static s;
  function int h(int a);
    int u;
    u = a;
    return u;
  endfunction
endpackage
