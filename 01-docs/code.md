# OS/90 C Code

## C89 Only

All C code must be C89-compliant and may use GNU extensions present in GCC version 2.7.2.1. Use of non-ANSI features should be minimized.

## Indentation

3 spaces is prefered, 4 is allowed. The reason for spaces is that tabs do not have a consistent translation to spaces.

## Brackets

All scope brackets should be on the same column.

## Names

```
struct structure
opaque_type_t
MACRO_CASE
Enumerator_Case
function_case
var_case
```

Significant identifier character rules in the C language should be totally ignored, since most compilers impose no serious limits, including GCC.

Variable names should be maximally descriptive. If a comment is needed to explain it and the code is not obvious about what it is used for, then it should be renamed.
