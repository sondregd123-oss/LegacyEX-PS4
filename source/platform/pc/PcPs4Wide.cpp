// PS4 (OpenOrbis): 2-byte wchar_t versions of the C library's wide-character functions.
//
// The game is built with -fshort-wchar (UTF-16 wchar_t, as on the Wii U and Windows) and reads
// UTF-16 data straight into wchar_t buffers. OpenOrbis' musl libc and libc++ are built with a
// 4-byte wchar_t, so their wcslen, wmemcpy, swprintf, ... walk and write twice as far as the
// game's buffers reach. The functions below replace them: this file is linked ahead of the
// libraries (and the PS4 link allows the duplicates libc++'s locale.cpp brings), so every call,
// including those from libc++'s ctype<wchar_t> vtable, lands here.
//
// Narrow text is treated as UTF-8. printf/scanf follow the ISO rules the game is written for:
// %s is a narrow string and %ls a wide one.
#ifdef PC_PS4

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#include <locale>

static_assert(sizeof(wchar_t) == 2, "PcPs4Wide.cpp expects -fshort-wchar");

namespace
{
typedef unsigned short Unit;

// Decodes one UTF-8 sequence. Returns the bytes used (at least 1); invalid bytes decode as
// themselves (Latin-1), so nothing is lost.
size_t DecodeUtf8(const unsigned char* s, size_t available, uint32_t* codePoint)
{
    const unsigned char lead = s[0];
    size_t length = 0;
    uint32_t value = 0;
    if (lead < 0x80)
    {
        *codePoint = lead;
        return 1;
    }
    if ((lead & 0xE0) == 0xC0)
    {
        length = 2;
        value = lead & 0x1F;
    }
    else if ((lead & 0xF0) == 0xE0)
    {
        length = 3;
        value = lead & 0x0F;
    }
    else if ((lead & 0xF8) == 0xF0)
    {
        length = 4;
        value = lead & 0x07;
    }
    if (length == 0 || length > available)
    {
        *codePoint = lead;
        return 1;
    }
    for (size_t i = 1; i < length; ++i)
    {
        if ((s[i] & 0xC0) != 0x80)
        {
            *codePoint = lead;
            return 1;
        }
        value = (value << 6) | (s[i] & 0x3F);
    }
    static const uint32_t kMinimum[5] = {0, 0, 0x80, 0x800, 0x10000};
    if (value < kMinimum[length] || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF))
    {
        *codePoint = lead;
        return 1;
    }
    *codePoint = value;
    return length;
}

// Reads one code point from UTF-16; lone surrogates come back as themselves.
size_t DecodeUtf16(const wchar_t* s, size_t available, uint32_t* codePoint)
{
    const uint32_t first = (Unit)s[0];
    if (first >= 0xD800 && first <= 0xDBFF && available >= 2)
    {
        const uint32_t second = (Unit)s[1];
        if (second >= 0xDC00 && second <= 0xDFFF)
        {
            *codePoint = 0x10000 + ((first - 0xD800) << 10) + (second - 0xDC00);
            return 2;
        }
    }
    *codePoint = first;
    return 1;
}

size_t EncodeUtf8(uint32_t c, char* out)
{
    if (c >= 0xD800 && c <= 0xDFFF)
        c = '?';
    if (c < 0x80)
    {
        out[0] = (char)c;
        return 1;
    }
    if (c < 0x800)
    {
        out[0] = (char)(0xC0 | (c >> 6));
        out[1] = (char)(0x80 | (c & 0x3F));
        return 2;
    }
    if (c < 0x10000)
    {
        out[0] = (char)(0xE0 | (c >> 12));
        out[1] = (char)(0x80 | ((c >> 6) & 0x3F));
        out[2] = (char)(0x80 | (c & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (c >> 18));
    out[1] = (char)(0x80 | ((c >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((c >> 6) & 0x3F));
    out[3] = (char)(0x80 | (c & 0x3F));
    return 4;
}

size_t EncodeUtf16(uint32_t c, wchar_t* out)
{
    if (c >= 0x10000)
    {
        c -= 0x10000;
        out[0] = (wchar_t)(0xD800 + (c >> 10));
        out[1] = (wchar_t)(0xDC00 + (c & 0x3FF));
        return 2;
    }
    out[0] = (wchar_t)c;
    return 1;
}

// Copies the ASCII prefix of a wide number into a narrow buffer for strtol/strtod.
size_t NarrowNumber(const wchar_t* s, char* buffer, size_t capacity)
{
    size_t i = 0;
    while (i + 1 < capacity && s[i] != 0 && (Unit)s[i] < 0x80)
    {
        buffer[i] = (char)s[i];
        ++i;
    }
    buffer[i] = 0;
    return i;
}

template <typename T, typename F> T WideToNumber(const wchar_t* s, wchar_t** end, F convert)
{
    char buffer[512];
    NarrowNumber(s, buffer, sizeof(buffer));
    char* narrowEnd = buffer;
    T value = convert(buffer, &narrowEnd);
    if (end != 0)
        *end = const_cast<wchar_t*>(s + (narrowEnd - buffer));
    return value;
}

// ---- printf ---------------------------------------------------------------------------------

struct WideOut
{
    wchar_t* buffer;
    size_t capacity; // including the terminator
    size_t count;    // characters produced, even past capacity

    void Put(wchar_t c)
    {
        if (count + 1 < capacity)
            buffer[count] = c;
        ++count;
    }
    void Pad(size_t n, wchar_t c)
    {
        for (size_t i = 0; i < n; ++i)
            Put(c);
    }
};

void PutNarrow(WideOut& out, const char* text, size_t length)
{
    for (size_t i = 0; i < length; ++i)
        out.Put((wchar_t)(unsigned char)text[i]);
}

int FormatWide(wchar_t* buffer, size_t capacity, const wchar_t* format, va_list args)
{
    WideOut out = {buffer, capacity, 0};
    for (const wchar_t* p = format; *p != 0;)
    {
        if (*p != L'%')
        {
            out.Put(*p++);
            continue;
        }
        const wchar_t* specStart = p++;
        if (*p == L'%')
        {
            out.Put(L'%');
            ++p;
            continue;
        }
        char spec[64];
        size_t specLength = 0;
        spec[specLength++] = '%';
        bool leftAlign = false;
        while (*p == L'-' || *p == L'+' || *p == L' ' || *p == L'#' || *p == L'0' || *p == L'\'')
        {
            if (*p == L'-')
                leftAlign = true;
            if (specLength < 16)
                spec[specLength++] = (char)*p;
            ++p;
        }
        int width = -1;
        if (*p == L'*')
        {
            width = va_arg(args, int);
            if (width < 0)
            {
                leftAlign = true;
                spec[specLength++] = '-';
                width = -width;
            }
            ++p;
        }
        else if (*p >= L'0' && *p <= L'9')
        {
            width = 0;
            while (*p >= L'0' && *p <= L'9')
                width = width * 10 + (*p++ - L'0');
        }
        int precision = -1;
        if (*p == L'.')
        {
            ++p;
            precision = 0;
            if (*p == L'*')
            {
                precision = va_arg(args, int);
                ++p;
            }
            else
            {
                while (*p >= L'0' && *p <= L'9')
                    precision = precision * 10 + (*p++ - L'0');
            }
        }
        if (width >= 0)
            specLength += (size_t)snprintf(spec + specLength, sizeof(spec) - specLength, "%d", width);
        if (precision >= 0)
            specLength += (size_t)snprintf(spec + specLength, sizeof(spec) - specLength, ".%d", precision);

        // Length modifier: 0 none, 1 hh, 2 h, 3 l, 4 ll, 5 L, 6 j, 7 z, 8 t
        int size = 0;
        if (*p == L'h')
        {
            size = p[1] == L'h' ? 1 : 2;
            p += size == 1 ? 2 : 1;
        }
        else if (*p == L'l')
        {
            size = p[1] == L'l' ? 4 : 3;
            p += size == 4 ? 2 : 1;
        }
        else if (*p == L'q')
        {
            size = 4;
            ++p;
        }
        else if (*p == L'L')
        {
            size = 5;
            ++p;
        }
        else if (*p == L'j')
        {
            size = 6;
            ++p;
        }
        else if (*p == L'z')
        {
            size = 7;
            ++p;
        }
        else if (*p == L't')
        {
            size = 8;
            ++p;
        }
        else if (*p == L'I' && p[1] == L'6' && p[2] == L'4')
        {
            size = 4;
            p += 3;
        }
        else if (*p == L'I' && p[1] == L'3' && p[2] == L'2')
            p += 3;

        const wchar_t conversion = *p;
        if (conversion == 0)
        {
            for (const wchar_t* q = specStart; q < p; ++q)
                out.Put(*q);
            break;
        }
        ++p;

        char number[512];
        int numberLength = -1;
        switch (conversion)
        {
        case L'd':
        case L'i':
        {
            static const char* const kSigned[] = {"d", "hhd", "hd", "ld", "lld", "lld", "jd", "zd", "td"};
            snprintf(spec + specLength, sizeof(spec) - specLength, "%s", kSigned[size]);
            switch (size)
            {
            case 3:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, long));
                break;
            case 4:
            case 5:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, long long));
                break;
            case 6:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, intmax_t));
                break;
            case 7:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, ptrdiff_t));
                break;
            case 8:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, ptrdiff_t));
                break;
            default:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, int));
                break;
            }
            break;
        }
        case L'u':
        case L'o':
        case L'x':
        case L'X':
        {
            static const char* const kUnsigned[] = {"", "hh", "h", "l", "ll", "ll", "j", "z", "t"};
            snprintf(spec + specLength, sizeof(spec) - specLength, "%s%c", kUnsigned[size], (char)conversion);
            switch (size)
            {
            case 3:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, unsigned long));
                break;
            case 4:
            case 5:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, unsigned long long));
                break;
            case 6:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, uintmax_t));
                break;
            case 7:
            case 8:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, size_t));
                break;
            default:
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, unsigned int));
                break;
            }
            break;
        }
        case L'f':
        case L'F':
        case L'e':
        case L'E':
        case L'g':
        case L'G':
        case L'a':
        case L'A':
            if (size == 5)
            {
                snprintf(spec + specLength, sizeof(spec) - specLength, "L%c", (char)conversion);
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, long double));
            }
            else
            {
                snprintf(spec + specLength, sizeof(spec) - specLength, "%c", (char)conversion);
                numberLength = snprintf(number, sizeof(number), spec, va_arg(args, double));
            }
            break;
        case L'p':
            snprintf(spec + specLength, sizeof(spec) - specLength, "p");
            numberLength = snprintf(number, sizeof(number), spec, va_arg(args, void*));
            break;
        case L'n':
        {
            void* target = va_arg(args, void*);
            const long long written = (long long)out.count;
            switch (size)
            {
            case 1:
                *static_cast<signed char*>(target) = (signed char)written;
                break;
            case 2:
                *static_cast<short*>(target) = (short)written;
                break;
            case 3:
                *static_cast<long*>(target) = (long)written;
                break;
            case 4:
            case 6:
                *static_cast<long long*>(target) = written;
                break;
            case 7:
            case 8:
                *static_cast<size_t*>(target) = (size_t)written;
                break;
            default:
                *static_cast<int*>(target) = (int)written;
                break;
            }
            break;
        }
        case L'c':
        case L'C':
        {
            const wchar_t c = size == 3 || conversion == L'C' ? (wchar_t)va_arg(args, wint_t)
                                                              : (wchar_t)(unsigned char)va_arg(args, int);
            if (!leftAlign && width > 1)
                out.Pad((size_t)(width - 1), L' ');
            out.Put(c);
            if (leftAlign && width > 1)
                out.Pad((size_t)(width - 1), L' ');
            break;
        }
        case L's':
        case L'S':
        {
            wchar_t* converted = 0;
            const wchar_t* text = 0;
            size_t length = 0;
            if (size == 3 || conversion == L'S')
            {
                text = va_arg(args, const wchar_t*);
                if (text == 0)
                    text = L"(null)";
                while (text[length] != 0 && (precision < 0 || length < (size_t)precision))
                    ++length;
            }
            else
            {
                const char* narrow = va_arg(args, const char*);
                if (narrow == 0)
                    narrow = "(null)";
                size_t bytes = 0;
                while (narrow[bytes] != 0 && (precision < 0 || bytes < (size_t)precision))
                    ++bytes;
                converted = static_cast<wchar_t*>(malloc((bytes * 2 + 1) * sizeof(wchar_t)));
                if (converted != 0)
                {
                    const unsigned char* in = reinterpret_cast<const unsigned char*>(narrow);
                    for (size_t i = 0; i < bytes;)
                    {
                        uint32_t c;
                        i += DecodeUtf8(in + i, bytes - i, &c);
                        length += EncodeUtf16(c, converted + length);
                    }
                }
                text = converted != 0 ? converted : L"";
            }
            if (!leftAlign && width > 0 && (size_t)width > length)
                out.Pad((size_t)width - length, L' ');
            for (size_t i = 0; i < length; ++i)
                out.Put(text[i]);
            if (leftAlign && width > 0 && (size_t)width > length)
                out.Pad((size_t)width - length, L' ');
            free(converted);
            break;
        }
        default:
            for (const wchar_t* q = specStart; q < p; ++q)
                out.Put(*q);
            break;
        }
        if (numberLength >= 0)
            PutNarrow(out, number, (size_t)numberLength < sizeof(number) ? (size_t)numberLength : sizeof(number) - 1);
    }
    if (capacity > 0)
        buffer[out.count < capacity ? out.count : capacity - 1] = 0;
    if (out.count >= capacity)
        return -1; // ISO swprintf: the output did not fit
    return (int)out.count;
}

// ---- scanf ----------------------------------------------------------------------------------

bool IsWideSpace(wchar_t c)
{
    return c == L' ' || (c >= L'\t' && c <= L'\r') || c == 0x85 || c == 0x1680 || (c >= 0x2000 && c <= 0x2006) ||
           (c >= 0x2008 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x205F || c == 0x3000;
}

void StoreSigned(void* target, int size, long long value)
{
    switch (size)
    {
    case 1:
        *static_cast<signed char*>(target) = (signed char)value;
        break;
    case 2:
        *static_cast<short*>(target) = (short)value;
        break;
    case 3:
        *static_cast<long*>(target) = (long)value;
        break;
    case 4:
    case 6:
        *static_cast<long long*>(target) = value;
        break;
    case 7:
    case 8:
        *static_cast<ptrdiff_t*>(target) = (ptrdiff_t)value;
        break;
    default:
        *static_cast<int*>(target) = (int)value;
        break;
    }
}

int ScanWide(const wchar_t* input, const wchar_t* format, va_list args)
{
    const wchar_t* in = input;
    int assigned = 0;
    bool convertedAny = false;
    for (const wchar_t* p = format; *p != 0;)
    {
        if (IsWideSpace(*p))
        {
            while (IsWideSpace(*p))
                ++p;
            while (IsWideSpace(*in))
                ++in;
            continue;
        }
        if (*p != L'%' || p[1] == L'%')
        {
            if (*p == L'%')
            {
                ++p;
                while (IsWideSpace(*in))
                    ++in;
            }
            if (*in == 0)
                return convertedAny ? assigned : EOF;
            if (*in != *p)
                return assigned;
            ++in;
            ++p;
            continue;
        }
        ++p;
        bool suppress = false;
        if (*p == L'*')
        {
            suppress = true;
            ++p;
        }
        size_t width = 0;
        while (*p >= L'0' && *p <= L'9')
            width = width * 10 + (size_t)(*p++ - L'0');
        int size = 0;
        if (*p == L'h')
        {
            size = p[1] == L'h' ? 1 : 2;
            p += size == 1 ? 2 : 1;
        }
        else if (*p == L'l')
        {
            size = p[1] == L'l' ? 4 : 3;
            p += size == 4 ? 2 : 1;
        }
        else if (*p == L'L' || *p == L'q')
        {
            size = *p == L'L' ? 5 : 4;
            ++p;
        }
        else if (*p == L'j' || *p == L'z' || *p == L't')
        {
            size = *p == L'j' ? 6 : (*p == L'z' ? 7 : 8);
            ++p;
        }
        const wchar_t conversion = *p;
        if (conversion == 0)
            break;
        ++p;

        if (conversion == L'n')
        {
            if (!suppress)
                StoreSigned(va_arg(args, void*), size, (long long)(in - input));
            continue;
        }
        if (conversion != L'c' && conversion != L'[')
        {
            while (IsWideSpace(*in))
                ++in;
        }
        if (*in == 0)
            return convertedAny ? assigned : EOF;

        if (conversion == L'c' || conversion == L's' || conversion == L'[' || conversion == L'S' ||
            conversion == L'C')
        {
            const bool wide = size == 3 || conversion == L'S' || conversion == L'C';
            bool negate = false;
            const wchar_t* setStart = 0;
            const wchar_t* setEnd = 0;
            if (conversion == L'[')
            {
                if (*p == L'^')
                {
                    negate = true;
                    ++p;
                }
                setStart = p;
                if (*p == L']')
                    ++p;
                while (*p != 0 && *p != L']')
                    ++p;
                setEnd = p;
                if (*p == L']')
                    ++p;
            }
            if (width == 0)
                width = conversion == L'c' || conversion == L'C' ? 1 : (size_t)-1;
            void* target = suppress ? 0 : va_arg(args, void*);
            size_t count = 0;
            while (*in != 0 && count < width)
            {
                const wchar_t c = *in;
                if (conversion == L's' || conversion == L'S')
                {
                    if (IsWideSpace(c))
                        break;
                }
                else if (conversion == L'[')
                {
                    bool inSet = false;
                    for (const wchar_t* s = setStart; s < setEnd; ++s)
                    {
                        if (s + 2 < setEnd && s[1] == L'-' && s != setStart)
                        {
                            if (c >= s[0] && c <= s[2])
                                inSet = true;
                            s += 2;
                        }
                        else if (*s == c)
                            inSet = true;
                    }
                    if (inSet == negate)
                        break;
                }
                if (target != 0)
                {
                    if (wide)
                        static_cast<wchar_t*>(target)[count] = c;
                    else
                        static_cast<char*>(target)[count] = (Unit)c < 0x100 ? (char)c : '?';
                }
                ++count;
                ++in;
            }
            if (count == 0)
                return assigned;
            if (target != 0 && conversion != L'c' && conversion != L'C')
            {
                if (wide)
                    static_cast<wchar_t*>(target)[count] = 0;
                else
                    static_cast<char*>(target)[count] = 0;
            }
            if (target != 0)
                ++assigned;
            convertedAny = true;
            continue;
        }

        char token[512];
        size_t limit = width == 0 || width >= sizeof(token) ? sizeof(token) - 1 : width;
        size_t length = 0;
        while (in[length] != 0 && length < limit && (Unit)in[length] < 0x80 && !IsWideSpace(in[length]))
        {
            token[length] = (char)in[length];
            ++length;
        }
        token[length] = 0;
        char* end = token;
        switch (conversion)
        {
        case L'd':
        case L'i':
        case L'u':
        case L'o':
        case L'x':
        case L'X':
        case L'p':
        {
            const int base = conversion == L'd' || conversion == L'u'
                                 ? 10
                                 : (conversion == L'i' ? 0 : (conversion == L'o' ? 8 : 16));
            long long value = 0;
            if (conversion == L'd' || conversion == L'i')
                value = strtoll(token, &end, base);
            else
                value = (long long)strtoull(token, &end, base);
            if (end == token)
                return assigned;
            if (!suppress)
            {
                if (conversion == L'p')
                    *va_arg(args, void**) = (void*)(uintptr_t)value;
                else
                    StoreSigned(va_arg(args, void*), size, value);
                ++assigned;
            }
            break;
        }
        case L'f':
        case L'F':
        case L'e':
        case L'E':
        case L'g':
        case L'G':
        case L'a':
        case L'A':
        {
            const long double value = strtold(token, &end);
            if (end == token)
                return assigned;
            if (!suppress)
            {
                if (size == 5)
                    *va_arg(args, long double*) = value;
                else if (size == 3)
                    *va_arg(args, double*) = (double)value;
                else
                    *va_arg(args, float*) = (float)value;
                ++assigned;
            }
            break;
        }
        default:
            return assigned;
        }
        in += end - token;
        convertedAny = true;
    }
    return assigned;
}
} // namespace

extern "C" {

size_t wcslen(const wchar_t* s)
{
    const wchar_t* p = s;
    while (*p != 0)
        ++p;
    return (size_t)(p - s);
}

size_t wcsnlen(const wchar_t* s, size_t n)
{
    size_t i = 0;
    while (i < n && s[i] != 0)
        ++i;
    return i;
}

int wcscmp(const wchar_t* a, const wchar_t* b)
{
    while (*a != 0 && *a == *b)
    {
        ++a;
        ++b;
    }
    return (Unit)*a < (Unit)*b ? -1 : ((Unit)*a > (Unit)*b ? 1 : 0);
}

int wcsncmp(const wchar_t* a, const wchar_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
            return (Unit)a[i] < (Unit)b[i] ? -1 : 1;
        if (a[i] == 0)
            return 0;
    }
    return 0;
}

wchar_t* wcscpy(wchar_t* d, const wchar_t* s)
{
    wchar_t* r = d;
    while ((*d++ = *s++) != 0)
    {
    }
    return r;
}

wchar_t* wcsncpy(wchar_t* d, const wchar_t* s, size_t n)
{
    size_t i = 0;
    for (; i < n && s[i] != 0; ++i)
        d[i] = s[i];
    for (; i < n; ++i)
        d[i] = 0;
    return d;
}

wchar_t* wcscat(wchar_t* d, const wchar_t* s)
{
    wcscpy(d + wcslen(d), s);
    return d;
}

wchar_t* wcsncat(wchar_t* d, const wchar_t* s, size_t n)
{
    wchar_t* end = d + wcslen(d);
    size_t i = 0;
    for (; i < n && s[i] != 0; ++i)
        end[i] = s[i];
    end[i] = 0;
    return d;
}

wchar_t* wcschr(const wchar_t* s, wchar_t c)
{
    for (;; ++s)
    {
        if (*s == c)
            return const_cast<wchar_t*>(s);
        if (*s == 0)
            return 0;
    }
}

wchar_t* wcsrchr(const wchar_t* s, wchar_t c)
{
    const wchar_t* found = 0;
    for (;; ++s)
    {
        if (*s == c)
            found = s;
        if (*s == 0)
            return const_cast<wchar_t*>(found);
    }
}

wchar_t* wcsstr(const wchar_t* haystack, const wchar_t* needle)
{
    if (*needle == 0)
        return const_cast<wchar_t*>(haystack);
    const size_t length = wcslen(needle);
    for (; *haystack != 0; ++haystack)
    {
        if (*haystack == *needle && wcsncmp(haystack, needle, length) == 0)
            return const_cast<wchar_t*>(haystack);
    }
    return 0;
}

wchar_t* wmemchr(const wchar_t* s, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (s[i] == c)
            return const_cast<wchar_t*>(s + i);
    }
    return 0;
}

int wmemcmp(const wchar_t* a, const wchar_t* b, size_t n)
{
    for (size_t i = 0; i < n; ++i)
    {
        if (a[i] != b[i])
            return (Unit)a[i] < (Unit)b[i] ? -1 : 1;
    }
    return 0;
}

wchar_t* wmemcpy(wchar_t* d, const wchar_t* s, size_t n)
{
    return static_cast<wchar_t*>(memcpy(d, s, n * sizeof(wchar_t)));
}

wchar_t* wmemmove(wchar_t* d, const wchar_t* s, size_t n)
{
    return static_cast<wchar_t*>(memmove(d, s, n * sizeof(wchar_t)));
}

wchar_t* wmemset(wchar_t* d, wchar_t c, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        d[i] = c;
    return d;
}

int wcscoll(const wchar_t* a, const wchar_t* b)
{
    return wcscmp(a, b);
}

size_t wcsxfrm(wchar_t* d, const wchar_t* s, size_t n)
{
    const size_t length = wcslen(s);
    if (n > 0)
    {
        const size_t copy = length < n ? length : n - 1;
        memcpy(d, s, copy * sizeof(wchar_t));
        d[copy] = 0;
    }
    return length;
}

long wcstol(const wchar_t* s, wchar_t** end, int base)
{
    return WideToNumber<long>(s, end, [base](const char* t, char** e) { return strtol(t, e, base); });
}

unsigned long wcstoul(const wchar_t* s, wchar_t** end, int base)
{
    return WideToNumber<unsigned long>(s, end, [base](const char* t, char** e) { return strtoul(t, e, base); });
}

long long wcstoll(const wchar_t* s, wchar_t** end, int base)
{
    return WideToNumber<long long>(s, end, [base](const char* t, char** e) { return strtoll(t, e, base); });
}

unsigned long long wcstoull(const wchar_t* s, wchar_t** end, int base)
{
    return WideToNumber<unsigned long long>(s, end,
                                            [base](const char* t, char** e) { return strtoull(t, e, base); });
}

double wcstod(const wchar_t* s, wchar_t** end)
{
    return WideToNumber<double>(s, end, [](const char* t, char** e) { return strtod(t, e); });
}

float wcstof(const wchar_t* s, wchar_t** end)
{
    return WideToNumber<float>(s, end, [](const char* t, char** e) { return strtof(t, e); });
}

long double wcstold(const wchar_t* s, wchar_t** end)
{
    return WideToNumber<long double>(s, end, [](const char* t, char** e) { return strtold(t, e); });
}

size_t mbstowcs(wchar_t* d, const char* s, size_t n)
{
    const unsigned char* in = reinterpret_cast<const unsigned char*>(s);
    const size_t available = strlen(s);
    size_t used = 0;
    size_t written = 0;
    while (used < available)
    {
        uint32_t c;
        const size_t step = DecodeUtf8(in + used, available - used, &c);
        wchar_t units[2];
        const size_t unitCount = EncodeUtf16(c, units);
        if (d != 0)
        {
            if (written + unitCount > n)
                return written;
            for (size_t i = 0; i < unitCount; ++i)
                d[written + i] = units[i];
        }
        written += unitCount;
        used += step;
    }
    if (d != 0 && written < n)
        d[written] = 0;
    return written;
}

size_t wcstombs(char* d, const wchar_t* s, size_t n)
{
    const size_t available = wcslen(s);
    size_t used = 0;
    size_t written = 0;
    while (used < available)
    {
        uint32_t c;
        used += DecodeUtf16(s + used, available - used, &c);
        char bytes[4];
        const size_t byteCount = EncodeUtf8(c, bytes);
        if (d != 0)
        {
            if (written + byteCount > n)
                return written;
            memcpy(d + written, bytes, byteCount);
        }
        written += byteCount;
    }
    if (d != 0 && written < n)
        d[written] = 0;
    return written;
}

int vswprintf(wchar_t* buffer, size_t capacity, const wchar_t* format, va_list args)
{
    return FormatWide(buffer, capacity, format, args);
}

int swprintf(wchar_t* buffer, size_t capacity, const wchar_t* format, ...)
{
    va_list args;
    va_start(args, format);
    const int result = FormatWide(buffer, capacity, format, args);
    va_end(args);
    return result;
}

int vswscanf(const wchar_t* input, const wchar_t* format, va_list args)
{
    return ScanWide(input, format, args);
}

int swscanf(const wchar_t* input, const wchar_t* format, ...)
{
    va_list args;
    va_start(args, format);
    const int result = ScanWide(input, format, args);
    va_end(args);
    return result;
}

// musl's iswspace looks the character up with wcschr in a table of 4-byte wchar_t, which the
// 2-byte wcschr above would misread, so answer it here.
int iswspace(wint_t c)
{
    return c != 0 && c <= 0xFFFF && IsWideSpace((wchar_t)c);
}

} // extern "C"

// libc++'s ctype<wchar_t> (built with a 4-byte wchar_t) steps through wchar_t arrays in its
// array forms, which wide streams use to widen and parse numbers. Its vtable names these by
// symbol, so these definitions replace them.
namespace std
{
inline namespace __1
{
namespace
{
ctype_base::mask Classify(wchar_t c)
{
    const wint_t w = (Unit)c;
    ctype_base::mask m = 0;
    if (iswspace(w))
        m |= ctype_base::space;
    if (iswprint(w))
        m |= ctype_base::print;
    if (iswcntrl(w))
        m |= ctype_base::cntrl;
    if (iswupper(w))
        m |= ctype_base::upper;
    if (iswlower(w))
        m |= ctype_base::lower;
    if (iswalpha(w))
        m |= ctype_base::alpha;
    if (iswdigit(w))
        m |= ctype_base::digit;
    if (iswpunct(w))
        m |= ctype_base::punct;
    if (iswxdigit(w))
        m |= ctype_base::xdigit;
    if (iswblank(w))
        m |= ctype_base::blank;
    return m;
}
} // namespace

const wchar_t* ctype<wchar_t>::do_is(const wchar_t* low, const wchar_t* high, mask* vec) const
{
    for (; low != high; ++low, ++vec)
        *vec = Classify(*low);
    return low;
}

const wchar_t* ctype<wchar_t>::do_scan_is(mask m, const wchar_t* low, const wchar_t* high) const
{
    for (; low != high; ++low)
    {
        if ((Classify(*low) & m) != 0)
            break;
    }
    return low;
}

const wchar_t* ctype<wchar_t>::do_scan_not(mask m, const wchar_t* low, const wchar_t* high) const
{
    for (; low != high; ++low)
    {
        if ((Classify(*low) & m) == 0)
            break;
    }
    return low;
}

const wchar_t* ctype<wchar_t>::do_toupper(wchar_t* low, const wchar_t* high) const
{
    for (; low != high; ++low)
        *low = (wchar_t)towupper((Unit)*low);
    return low;
}

const wchar_t* ctype<wchar_t>::do_tolower(wchar_t* low, const wchar_t* high) const
{
    for (; low != high; ++low)
        *low = (wchar_t)towlower((Unit)*low);
    return low;
}

const char* ctype<wchar_t>::do_widen(const char* low, const char* high, wchar_t* dest) const
{
    for (; low != high; ++low, ++dest)
        *dest = (wchar_t)(unsigned char)*low;
    return low;
}

const wchar_t* ctype<wchar_t>::do_narrow(const wchar_t* low, const wchar_t* high, char dfault, char* dest) const
{
    for (; low != high; ++low, ++dest)
        *dest = (Unit)*low < 0x80 ? (char)*low : dfault;
    return low;
}
} // namespace __1
} // namespace std

#endif // PC_PS4
