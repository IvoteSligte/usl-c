#include <stdbool.h>

bool canTypeCoerceToFloat(const char* type) __attribute__((nonnull));

bool isTypeNumeric(const char* type) __attribute__((nonnull));

bool isTypeSigned(const char* type) __attribute__((nonnull));

bool canScalarTypeCoerceTo(const char* sub, const char* super) __attribute__((nonnull));

// Returns true if one of the given types can be coerced to the other, or the types are equal.
bool canScalarTypesCoerce(const char* left, const char* right) __attribute__((nonnull));
