// A version_specifier reserves only the keywords of its own table and the older ones (22.14).
`begin_keywords "1364-2005"
module control;
  integer logic;
endmodule
`end_keywords

`begin_keywords "1364-1995"
module finding_1995;
  integer design;
endmodule
`end_keywords

`begin_keywords "1364-2005"
module finding_2005;
  integer class;
endmodule
`end_keywords
// Line 10: "design" came with 1364-2001, line 16: "class" came with 1800-2005; HLC still reserves both
// Control: line 4, "logic" also came with 1800-2005 and is accepted as a name
// tables.py tries every keyword of Tables 22-1 to 22-6 with each older version; tables.txt has the result
