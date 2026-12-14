# Types

## Numbers
Numbers come in four families, each at four widths.

| Family | 8 bits | 16 bits | 32 bits | 64 bits |
|---|---|---|---|---|
| Signed integers | `int8` | `int16` | `int32` | `int` |
| Unsigned integers | `byte` | `uint16` | `uint32` | `uint` |
| Floats | `flt8` | `flt16` | `flt32` | `flt` |
| Posits | `pst8` | `pst16` | `pst32` | `pst` |

`int64`, `uint64`, `uint8`, `flt64` and `pst64` are other names for `int`, `uint`, `byte`, `flt` and `pst`, the same types; messages use the shorter names.

Integers are two's complement. `flt32` and `flt` are IEEE binary32 and binary64, `flt16` is IEEE binary16, and `flt8` is OCP FP8 E5M2: five exponent bits and two fraction bits, with infinities and NaN, the high byte of a `flt16`. Posits have two exponent bits at every width, as the Posit Standard (2022) has them, so a narrower posit holds a subset of the values a wider one does.

### Conversions
A number converts to a wider one of its own family without a cast, since nothing is lost: `int8` to `int16` to `int32` to `int`, `byte` to `uint16` to `uint32` to `uint`, and likewise for floats and posits.
```
var int8 small = -5;
var int wide = small;      // -5
```
Every other conversion is written `x{T}`: narrowing, between signed and unsigned, and between integers, floats and posits. Narrowing an integer keeps its low bits, a float or a posit is rounded to the nearest value, and a float or a posit converted to an integer is truncated toward zero.
```
var int big = 300;
var int8 low = big{int8};          // 44
var flt16 half = 2.75;
var int8 cut = half{int8};         // 2
```
A literal needs no cast where its value fits the type it is given: an integer literal in an integer type's range, a float literal within a float type's finite range, any posit literal in a posit type.
```
var uint16 port = 8080;
var int8 least = -128;
var flt8 most = 57344.0;
var int8 over = 128;               // error: 128 is not an int8
```

### Arithmetic
Arithmetic on operands of one family works at the widest of them, and a literal operand takes the type of the others where it fits:
```
var int8 a = 100;
var int16 b = 1000;
var int16 c = a + b;               // int8 widens to int16
var int8 d = a + 1;                // the literal is an int8
```
Operands of different families need a cast. Comparisons follow the same rule, comparing at the wider type, or at the other operand's type when one side is a literal.

An integer result wraps at its type's width, as `int` and `uint` wrap at 64 bits. A float result is rounded to its type's precision, overflowing to infinity, and a posit result is rounded to its type's width, never to zero or NaR from a value that is neither.
```
var int8 x = 127;
x++;                               // -128
var flt16 h = 65504.0;
h = h * 2.0;                       // inf
```
