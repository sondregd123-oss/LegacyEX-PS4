#include "game/core/StringConversion.hpp"

#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <iomanip>
#include <sstream>

#include "nn/nex/StringConversion.hpp"

std::wstring char16towstring(const char16_t* text, size_t capacity)
{
    std::wstring result;
    for (size_t index = 0; index < capacity && text[index] != 0; ++index)
        result += static_cast<wchar_t>(text[index]);
    return result;
}

void charTowchar_tArray(const char* text, wchar_t* destination, unsigned int capacity)
{
    bool finished = false;
    wchar_t* start = destination;
    for (;;)
    {
        *destination = *text;
        if (*text == '\0')
            finished = true;
        ++text;
        ++destination;
        if (finished)
            break;
        if (capacity <= (unsigned int)(destination - start))
            return;
    }
}

bool compareStrings(const std::wstring& first, const std::wstring& second)
{
    return std::wcscmp(first.c_str(), second.c_str()) < 0;
}

wchar_t* stringtowchararray(const std::string& text)
{
    static wchar_t buffer[256];

    const std::string::size_type length = text.size();
    for (std::string::size_type index = 0; index < length; ++index)
        buffer[index] = static_cast<signed char>(text[index]);
    buffer[length] = 0;
    return buffer;
}

std::wstring convStringToWstring(wchar_t* text)
{
    return std::wstring(text);
}

std::wstring convStringToWstring(const std::string& text)
{
    const unsigned int length = static_cast<unsigned int>(text.size());
    wchar_t* buffer = new wchar_t[length + 1];
    nn::nex::StringConversion::Utf8ToWideChar(text.c_str(), buffer, length + 1);
    std::wstring result;
    result.assign(buffer, std::wcslen(buffer));
    delete[] buffer;
    return result;
}

std::wstring convUtf8ToWstring(const char* text)
{
    return convStringToWstring(std::string(text));
}

std::string convWstringToString(const std::wstring& text)
{
    char* buffer = new char[text.size() + 1];
    std::string result;
    result.assign(buffer, std::strlen(buffer));
    delete[] buffer;
    return result;
}

template <typename T>
std::wstring _toString(T value)
{
    std::wostringstream stream;
    stream << value;
    return stream.str();
}

#ifdef PC_PS4
// The PS4 build's C++ library (libc++ on musl) cannot read numbers from wide streams: every
// wistringstream >> number gives 0. Numbers are parsed with the C library instead, from the
// string's ASCII characters, with the same results the streams give elsewhere.
static std::string NarrowAscii(const std::wstring& value)
{
    std::string text;
    text.reserve(value.size());
    for (std::wstring::size_type i = 0; i < value.size(); ++i)
        text.push_back(value[i] < 0x80 ? static_cast<char>(value[i]) : '?');
    return text;
}

template <typename T>
T _fromString(const std::wstring& value)
{
    const std::string text = NarrowAscii(value);
    if (static_cast<T>(0.5) != 0) // float, double
        return static_cast<T>(std::strtod(text.c_str(), 0));
    return static_cast<T>(std::strtoll(text.c_str(), 0, 10));
}
#else
template <typename T>
T _fromString(const std::wstring& value)
{
    std::wistringstream stream(value);
    T result = T();
    stream >> result;
    return result;
}
#endif

template <typename T>
std::wstring _toHexString(T value)
{
    std::wostringstream stream;
    stream << std::hex << value;
    return stream.str();
}

template <typename T>
T _fromHEXString(const std::wstring& value)
{
#ifdef PC_PS4
    return static_cast<T>(std::strtoull(NarrowAscii(value).c_str(), 0, 16));
#else
    std::wistringstream stream(value);
    T result = T();
    stream >> std::hex >> result;
    return result;
#endif
}

template std::wstring _toString<bool>(bool);
template std::wstring _toString<short>(short);
template std::wstring _toString<unsigned short>(unsigned short);
template std::wstring _toString<unsigned char>(unsigned char);
template std::wstring _toString<int>(int);
template std::wstring _toString<unsigned int>(unsigned int);
template std::wstring _toString<float>(float);
template std::wstring _toString<double>(double);
template std::wstring _toString<long long>(long long);
template std::wstring _toString<unsigned long long>(unsigned long long);
template std::wstring _toString<const Direction*>(const Direction*);
template std::wstring _toString<Block*>(Block*);
template std::wstring _toString<const BlockState*>(const BlockState*);

template bool _fromString<bool>(const std::wstring&);
template unsigned short _fromString<unsigned short>(const std::wstring&);
template int _fromString<int>(const std::wstring&);
template unsigned int _fromString<unsigned int>(const std::wstring&);
template float _fromString<float>(const std::wstring&);
template double _fromString<double>(const std::wstring&);
template long long _fromString<long long>(const std::wstring&);

template std::wstring _toHexString<long long>(long long);
template long long _fromHEXString<long long>(const std::wstring&);
template int _fromHEXString<int>(const std::wstring&);
