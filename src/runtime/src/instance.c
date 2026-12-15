#include "instance.h"
#include "posit.h"

#include <math.h>
#include <string.h>

// The two switches below are the runtime's whole account of how wide a
// primitive is. Nothing in the image restates it, so these and
// primitiveByteInfo in 2_staticfields.go are a hand-kept pair like the opcode
// table — and unlike the opcode table, a disagreement here is silent rather
// than fatal: a member read one byte too narrow still reads.
//
// They are switches over the enum with no default, so a primitive added to
//ZamPrimitive without a width fails the build rather than falling through to
// one it was never given.

uint64_t zam_primitive_bytes(ZamPrimitive primitive) {
    switch (primitive) {
    case ZAMPRIMITIVE_VOID:
        return ZAMVOID_BYTES;
    case ZAMPRIMITIVE_BOOL:
        return ZAMBOOL_BYTES;
    case ZAMPRIMITIVE_CHAR:
        return ZAMCHAR_BYTES;
    case ZAMPRIMITIVE_BYTE:
        return ZAMBYTE_BYTES;
    case ZAMPRIMITIVE_INT:
        return ZAMINT_BYTES;
    case ZAMPRIMITIVE_FLOAT:
        return ZAMFLOAT_BYTES;
    case ZAMPRIMITIVE_STRING:
        return ZAMSTRING_BYTES;
    case ZAMPRIMITIVE_TYPE:
        return ZAMTYPE_BYTES;
    case ZAMPRIMITIVE_ANY:
        return ZAMANY_BYTES;
    case ZAMPRIMITIVE_UINT:
        return ZAMUINT_BYTES;
    case ZAMPRIMITIVE_POSIT:
        return ZAMPOSIT_BYTES;
    case ZAMPRIMITIVE_INT8:
    case ZAMPRIMITIVE_FLOAT8:
    case ZAMPRIMITIVE_POSIT8:
    case ZAMPRIMITIVE_INT16:
    case ZAMPRIMITIVE_UINT16:
    case ZAMPRIMITIVE_FLOAT16:
    case ZAMPRIMITIVE_POSIT16:
    case ZAMPRIMITIVE_INT32:
    case ZAMPRIMITIVE_UINT32:
    case ZAMPRIMITIVE_FLOAT32:
    case ZAMPRIMITIVE_POSIT32:
        return zam_primitive_bits(primitive) / 8;
    case ZAMPRIMITIVE_COUNT:
        break;
    }
    zam_die(ZAMEXIT_IMAGE, "no primitive is numbered %u\n",
            (unsigned)primitive);
}

uint64_t zam_primitive_align(ZamPrimitive primitive) {
    switch (primitive) {
    case ZAMPRIMITIVE_VOID:
        return ZAMVOID_ALIGN;
    case ZAMPRIMITIVE_BOOL:
        return ZAMBOOL_ALIGN;
    case ZAMPRIMITIVE_CHAR:
        return ZAMCHAR_ALIGN;
    case ZAMPRIMITIVE_BYTE:
        return ZAMBYTE_ALIGN;
    case ZAMPRIMITIVE_INT:
        return ZAMINT_ALIGN;
    case ZAMPRIMITIVE_FLOAT:
        return ZAMFLOAT_ALIGN;
    case ZAMPRIMITIVE_STRING:
        return ZAMSTRING_ALIGN;
    case ZAMPRIMITIVE_TYPE:
        return ZAMTYPE_ALIGN;
    case ZAMPRIMITIVE_ANY:
        return ZAMANY_ALIGN;
    case ZAMPRIMITIVE_UINT:
        return ZAMUINT_ALIGN;
    case ZAMPRIMITIVE_POSIT:
        return ZAMPOSIT_ALIGN;
    case ZAMPRIMITIVE_INT8:
    case ZAMPRIMITIVE_FLOAT8:
    case ZAMPRIMITIVE_POSIT8:
    case ZAMPRIMITIVE_INT16:
    case ZAMPRIMITIVE_UINT16:
    case ZAMPRIMITIVE_FLOAT16:
    case ZAMPRIMITIVE_POSIT16:
    case ZAMPRIMITIVE_INT32:
    case ZAMPRIMITIVE_UINT32:
    case ZAMPRIMITIVE_FLOAT32:
    case ZAMPRIMITIVE_POSIT32:
        return zam_primitive_bits(primitive) / 8;
    case ZAMPRIMITIVE_COUNT:
        break;
    }
    zam_die(ZAMEXIT_IMAGE, "no primitive is numbered %u\n",
            (unsigned)primitive);
}

uint64_t zam_primitive_bits(ZamPrimitive primitive) {
    switch (primitive) {
    case ZAMPRIMITIVE_INT8:
    case ZAMPRIMITIVE_FLOAT8:
    case ZAMPRIMITIVE_POSIT8:
        return 8;
    case ZAMPRIMITIVE_INT16:
    case ZAMPRIMITIVE_UINT16:
    case ZAMPRIMITIVE_FLOAT16:
    case ZAMPRIMITIVE_POSIT16:
        return 16;
    case ZAMPRIMITIVE_INT32:
    case ZAMPRIMITIVE_UINT32:
    case ZAMPRIMITIVE_FLOAT32:
    case ZAMPRIMITIVE_POSIT32:
        return 32;
    default:
        return 0;
    }
}

ZamPrimitive zam_primitive_canonical(ZamPrimitive primitive, ZamWord *word) {
    uint64_t bits = zam_primitive_bits(primitive);
    switch (primitive) {
    case ZAMPRIMITIVE_INT8:
    case ZAMPRIMITIVE_INT16:
    case ZAMPRIMITIVE_INT32:
        *word = (ZamWord)((int64_t)(*word << (64 - bits)) >> (64 - bits));
        return ZAMPRIMITIVE_INT;
    case ZAMPRIMITIVE_UINT16:
    case ZAMPRIMITIVE_UINT32:
        return ZAMPRIMITIVE_UINT;
    case ZAMPRIMITIVE_FLOAT32: {
        uint32_t narrow = (uint32_t)*word;
        float f;
        memcpy(&f, &narrow, sizeof f);
        double d = f;
        memcpy(word, &d, sizeof d);
        return ZAMPRIMITIVE_FLOAT;
    }
    case ZAMPRIMITIVE_FLOAT16: {
        double d = zam_float16_to_double((uint16_t)*word);
        memcpy(word, &d, sizeof d);
        return ZAMPRIMITIVE_FLOAT;
    }
    case ZAMPRIMITIVE_FLOAT8: {
        double d = zam_float8_to_double((uint8_t)*word);
        memcpy(word, &d, sizeof d);
        return ZAMPRIMITIVE_FLOAT;
    }
    case ZAMPRIMITIVE_POSIT8:
    case ZAMPRIMITIVE_POSIT16:
    case ZAMPRIMITIVE_POSIT32:
        *word <<= 64 - bits;
        return ZAMPRIMITIVE_POSIT;
    default:
        return primitive;
    }
}

// A binary16 is a sign, five exponent bits biased by 15 and ten fraction
// bits; an exponent of zero is subnormal and one of all ones is infinity or NaN.
double zam_float16_to_double(uint16_t bits) {
    int exponent = (bits >> 10) & 0x1F;
    int fraction = bits & 0x3FF;
    double magnitude;
    if (exponent == 0)
        magnitude = ldexp(fraction, -24);
    else if (exponent == 0x1F)
        magnitude = fraction != 0 ? NAN : INFINITY;
    else
        magnitude = ldexp(fraction + 0x400, exponent - 25);
    return (bits & 0x8000) != 0 ? -magnitude : magnitude;
}

double zam_float8_to_double(uint8_t bits) {
    return zam_float16_to_double((uint16_t)(bits << 8));
}

// E5M2 has five exponent bits biased by 15 and two fraction bits, so a normal
// value is 1.ff times a power of two from -14 to 15 and a subnormal one is a
// multiple of 2^-16 below 2^-14.
uint8_t zam_float8_from_double(double value) {
    uint8_t sign = signbit(value) ? 0x80 : 0;
    if (isnan(value))
        return sign | 0x7F;
    if (isinf(value))
        return sign | 0x7C;
    double magnitude = fabs(value);
    if (magnitude == 0)
        return sign;
    int power;
    frexp(magnitude, &power);
    int exponent = power - 1 + 15;
    if (exponent < 1) {
        double steps = nearbyint(ldexp(magnitude, 16));
        if (steps >= 4)
            return sign | 0x04;
        return sign | (uint8_t)steps;
    }
    double significand = nearbyint(ldexp(magnitude, 2 - (power - 1)));
    if (significand == 8) {
        significand = 4;
        exponent++;
    }
    if (exponent >= 0x1F)
        return sign | 0x7C;
    return sign | (uint8_t)(exponent << 2) | (uint8_t)(significand - 4);
}
