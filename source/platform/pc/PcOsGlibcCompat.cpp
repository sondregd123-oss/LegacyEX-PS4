#if defined(PC_SERVER_PROGRAM) && defined(__gnu_linux__)

#include <stdarg.h>

#if defined(__x86_64__)
#define PC_GLIBC_BASE_VERSION "GLIBC_2.2.5"
#elif defined(__aarch64__)
#define PC_GLIBC_BASE_VERSION "GLIBC_2.17"
#else
#error "PcOsGlibcCompat.cpp does not know the first glibc version of this processor"
#endif

#define PC_OLD_MATH(name) __asm__(".symver PcOld_" #name "," #name "@" PC_GLIBC_BASE_VERSION)

PC_OLD_MATH(acosf);
PC_OLD_MATH(asinf);
PC_OLD_MATH(atan2f);
PC_OLD_MATH(sqrtf);
PC_OLD_MATH(fmod);
PC_OLD_MATH(fmodf);

extern "C"
{
struct _IO_FILE;

float PcOld_acosf(float value);
float PcOld_asinf(float value);
float PcOld_atan2f(float y, float x);
float PcOld_sqrtf(float value);
double PcOld_fmod(double value, double divisor);
float PcOld_fmodf(float value, float divisor);

long PcOld_strtol(const char* text, char** end, int base) __asm__("strtol");
long long PcOld_strtoll(const char* text, char** end, int base) __asm__("strtoll");
unsigned long PcOld_strtoul(const char* text, char** end, int base) __asm__("strtoul");
unsigned long long PcOld_strtoull(const char* text, char** end, int base) __asm__("strtoull");
long PcOld_wcstol(const wchar_t* text, wchar_t** end, int base) __asm__("wcstol");
unsigned long PcOld_wcstoul(const wchar_t* text, wchar_t** end, int base) __asm__("wcstoul");
int PcOld_vsscanf(const char* text, const char* format, va_list arguments) __asm__("vsscanf");
int PcOld_vfscanf(_IO_FILE* file, const char* format, va_list arguments) __asm__("vfscanf");
int PcOld_vswscanf(const wchar_t* text, const wchar_t* format, va_list arguments) __asm__("vswscanf");
long getrandom(void* buffer, unsigned long length, unsigned int flags);

unsigned int arc4random()
{
    const int kAttempts = 64;
    unsigned int value = 0;
    unsigned long filled = 0;
    for (int attempt = 0; attempt < kAttempts && filled < sizeof(value); ++attempt)
    {
        const long count = getrandom(reinterpret_cast<char*>(&value) + filled, sizeof(value) - filled, 0);
        if (count > 0)
            filled += static_cast<unsigned long>(count);
    }
    return value;
}

float __wrap_acosf(float value)
{
    return PcOld_acosf(value);
}

float __wrap_asinf(float value)
{
    return PcOld_asinf(value);
}

float __wrap_atan2f(float y, float x)
{
    return PcOld_atan2f(y, x);
}

float __wrap_sqrtf(float value)
{
    return PcOld_sqrtf(value);
}

double __wrap_fmod(double value, double divisor)
{
    return PcOld_fmod(value, divisor);
}

float __wrap_fmodf(float value, float divisor)
{
    return PcOld_fmodf(value, divisor);
}

long __isoc23_strtol(const char* text, char** end, int base)
{
    return PcOld_strtol(text, end, base);
}

long long __isoc23_strtoll(const char* text, char** end, int base)
{
    return PcOld_strtoll(text, end, base);
}

unsigned long __isoc23_strtoul(const char* text, char** end, int base)
{
    return PcOld_strtoul(text, end, base);
}

unsigned long long __isoc23_strtoull(const char* text, char** end, int base)
{
    return PcOld_strtoull(text, end, base);
}

long __isoc23_wcstol(const wchar_t* text, wchar_t** end, int base)
{
    return PcOld_wcstol(text, end, base);
}

unsigned long __isoc23_wcstoul(const wchar_t* text, wchar_t** end, int base)
{
    return PcOld_wcstoul(text, end, base);
}

int __isoc23_sscanf(const char* text, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int result = PcOld_vsscanf(text, format, arguments);
    va_end(arguments);
    return result;
}

int __isoc23_fscanf(_IO_FILE* file, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int result = PcOld_vfscanf(file, format, arguments);
    va_end(arguments);
    return result;
}

int __isoc23_swscanf(const wchar_t* text, const wchar_t* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int result = PcOld_vswscanf(text, format, arguments);
    va_end(arguments);
    return result;
}
}

#endif
