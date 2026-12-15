# Fields

## Bit fields
A member of a struct or class may be declared a number of bits wide, its type `uint`, `int` or `char` and its width from 1 to that type's bits: 64 for `uint` and `int`, 32 for `char`.
```
struct Header {
    var uint:3 mode;
    var int:5 delta;
    var char:21 letter;
}
```
A bit field reads as its type, an `int` extended by its sign. A store keeps the low bits of what is stored and drops the rest, without a word: storing 9 into `mode` leaves 1, and a `char` cut short may not be a valid one.
```
var Header h;
h.mode = 9;                        // 1
h.delta = 31;                      // -1
```
The compiler lays a declaration's bit fields out together, packed into as few bytes as it can, so their layout is not one a native or another program may rely on. A bit field has no address of its own: `&h.mode` is an error. Statics, locals, parameters and tuple elements cannot be bit fields.

Bit fields that share bytes are written by reading those bytes, changing the field's bits and writing them back, so two threads writing neighboring bit fields of one instance at once may lose a write, as two threads writing one field may.
