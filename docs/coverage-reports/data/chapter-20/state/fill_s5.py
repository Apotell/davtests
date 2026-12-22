s=open('s5.md',encoding='utf-8').read()
intro=("Of the 44 subclauses of clause 20, 0 are Supported, 19 are Partially supported, 3 are Not supported (20.4.1, 20.7.1 and 20.16.3), 16 are Not tested and 6 are Not applicable. "
"Supported means every aspect that a test checked is right and no bug affects the subclause; Partially supported means a bug affects part of it and another part works (shown by a test or by a repro control); "
"Not supported means HLC gets every checked aspect wrong; Not tested means no test checks it (a repro may still show HLC's behaviour, named under Result); Not applicable means informative text or a pointer to another clause. "
"Test(s) lists the programs counted under the subclause in section 3, with a glob and its count when there are more than 5, and the counts under Result are the cases counted under the subclause. "
"No subclause is Supported: each of the 15 that have tests also has a bug that a repro shows.")
open('s5.md','w',encoding='utf-8').write(s.replace('@INTRO@',intro))
