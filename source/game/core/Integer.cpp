#include "game/core/Integer.hpp"

#include <climits>
#include <cwchar>

int Integer::parseInt(const std::wstring& value, int radix)
{
    long parsed = wcstol(value.c_str(), NULL, radix);
    if (parsed > INT_MAX)
        parsed = INT_MAX;
    if (parsed < INT_MIN)
        parsed = INT_MIN;
    return static_cast<int>(parsed);
}
