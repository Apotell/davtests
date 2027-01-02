// Copyright (C) 2019-2021  The SymbiFlow Authors.
//
// Use of this source code is governed by a ISC-style
// license that can be found in the LICENSE file or at
// https://opensource.org/licenses/ISC
//
// SPDX-License-Identifier: ISC


/*
:name: aborting_productions_break_and_return_2
:description: return statement test
:tags: 18.17.6
*/

function int F();
    int x;
    int return_on = 1;
    randsequence( main )
      main : first secondi third;
      first : { x = x + 20; };
      second : { if(return_on == 1) return; x = x + 10; };
      third : { x = x + 5;};
    endsequence
    return x;
endfunction

// 18.17.7: 'number' returns a value; ILLEGAL: 'nothing' has a return type, but its return has no expression
function automatic void ReturnValues(int n);
    randsequence( main )
      main : number nothing;
      int number : { return n + 1; };
      int nothing : { return; };
    endsequence
endfunction

// 18.17.7, ILLEGAL: the production returns int, the expression is a class handle
class Item;
endclass
function automatic void ReturnHandle(Item obj);
    randsequence( main )
      main : wrong;
      int wrong : { return obj; };
    endsequence
endfunction

// 18.17.7: the code block reads the value that the production 'count' returned
function automatic void ReadReturnedValue(int n);
    randsequence( main )
      main : count { n = count; };
      int count : { return 5; };
    endsequence
endfunction

// 18.17, ILLEGAL: hierarchical references to 'loc', a variable of a code block
module CodeBlockVariable;
    int x;
    initial begin : blk
      int v;
      randsequence( main )
        main : first second;
        first : { int loc; loc = 1; };
        second : { x = blk.first.loc; };
      endsequence
      x = blk.first.loc;
      x = blk.v;
    end
endmodule
