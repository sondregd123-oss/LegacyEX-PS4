// PS4: OpenGL 3.3 functions the renderer loads that PS4GL_GNM (an OpenGL ES 2-style driver) does
// not have. PcOsGlGetProcAddress (PcOsWindowPosix.cpp) asks here first, then the driver.
//
// Where ES 2 has an equivalent, the call is mapped onto it (DrawElementsBaseVertex, ClearBuffer*,
// VertexAttribIPointer, ...). The rest, uniform blocks, texture buffers, instancing, queries and
// compute, do nothing for now; the renderer gets those features replaced for the PS4 separately.
#ifdef PC_PS4

#include <GL/glcorearb.h>
#include <string.h>

// From ps4gl.h, which is not included here: it brings the GLES2 headers, which clash with
// glcorearb.h.
extern "C" void* ps4glGetProcAddress(const char* name);

namespace
{
template <typename T> T Driver(const char* name)
{
    return reinterpret_cast<T>(ps4glGetProcAddress(name));
}

#define PC_PS4_DRIVER(type, name)                                                                                      \
    static type name = 0;                                                                                              \
    if (name == 0)                                                                                                     \
        name = Driver<type>(#name);

void APIENTRY ShimBindBufferBase(GLenum, GLuint, GLuint)
{
}

void APIENTRY ShimBindBufferRange(GLenum, GLuint, GLuint, GLintptr, GLsizeiptr)
{
}

void APIENTRY ShimBindImageTexture(GLuint, GLuint, GLint, GLboolean, GLint, GLenum, GLenum)
{
}

void APIENTRY ShimBlendFuncSeparatei(GLuint buffer, GLenum srcRgb, GLenum dstRgb, GLenum srcAlpha, GLenum dstAlpha)
{
    if (buffer != 0)
        return;
    PC_PS4_DRIVER(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate)
    glBlendFuncSeparate(srcRgb, dstRgb, srcAlpha, dstAlpha);
}

void APIENTRY ShimClearBufferData(GLenum, GLenum, GLenum, GLenum, const void*)
{
}

void APIENTRY ShimClearBufferfv(GLenum buffer, GLint drawBuffer, const GLfloat* value)
{
    PC_PS4_DRIVER(PFNGLCLEARCOLORPROC, glClearColor)
    PC_PS4_DRIVER(PFNGLCLEARPROC, glClear)
    PC_PS4_DRIVER(PFNGLCLEARDEPTHFPROC, glClearDepthf)
    if (buffer == GL_COLOR && drawBuffer == 0)
    {
        glClearColor(value[0], value[1], value[2], value[3]);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    else if (buffer == GL_DEPTH)
    {
        glClearDepthf(value[0]);
        glClear(GL_DEPTH_BUFFER_BIT);
    }
}

void APIENTRY ShimClearBufferfi(GLenum buffer, GLint, GLfloat depth, GLint)
{
    PC_PS4_DRIVER(PFNGLCLEARPROC, glClear)
    PC_PS4_DRIVER(PFNGLCLEARDEPTHFPROC, glClearDepthf)
    if (buffer == GL_DEPTH_STENCIL)
    {
        glClearDepthf(depth);
        glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    }
}

void APIENTRY ShimClearBufferiv(GLenum, GLint, const GLint*)
{
}

void APIENTRY ShimClearBufferuiv(GLenum, GLint, const GLuint*)
{
}

void APIENTRY ShimClearDepth(GLdouble depth)
{
    PC_PS4_DRIVER(PFNGLCLEARDEPTHFPROC, glClearDepthf)
    glClearDepthf(static_cast<GLfloat>(depth));
}

void APIENTRY ShimClearTexImage(GLuint, GLint, GLenum, GLenum, const void*)
{
}

void APIENTRY ShimDisablei(GLenum cap, GLuint index)
{
    PC_PS4_DRIVER(PFNGLDISABLEPROC, glDisable)
    if (index == 0)
        glDisable(cap);
}

void APIENTRY ShimDispatchCompute(GLuint, GLuint, GLuint)
{
}

typedef void(APIENTRY* DrawRangeBaseVertexFn)(GLenum, GLuint, GLuint, GLsizei, GLenum, const void*, GLint);

void APIENTRY ShimDrawElementsBaseVertex(GLenum mode, GLsizei count, GLenum type, const void* indices, GLint base)
{
    PC_PS4_DRIVER(DrawRangeBaseVertexFn, glDrawRangeElementsBaseVertex)
    glDrawRangeElementsBaseVertex(mode, 0, 0, count, type, indices, base);
}

void APIENTRY ShimMultiDrawElementsBaseVertex(GLenum mode, const GLsizei* counts, GLenum type,
                                              const void* const* indices, GLsizei drawCount, const GLint* bases)
{
    PC_PS4_DRIVER(DrawRangeBaseVertexFn, glDrawRangeElementsBaseVertex)
    for (GLsizei i = 0; i < drawCount; ++i)
    {
        if (counts[i] > 0)
            glDrawRangeElementsBaseVertex(mode, 0, 0, counts[i], type, indices[i], bases[i]);
    }
}

void APIENTRY ShimGetActiveUniform(GLuint, GLuint, GLsizei bufSize, GLsizei* length, GLint* size, GLenum* type,
                                   GLchar* name)
{
    if (length)
        *length = 0;
    if (size)
        *size = 0;
    if (type)
        *type = 0;
    if (name && bufSize > 0)
        name[0] = 0;
}

void APIENTRY ShimGetQueryObjectui64v(GLuint, GLenum, GLuint64* value)
{
    if (value)
        *value = 0;
}

const GLubyte* APIENTRY ShimGetStringi(GLenum, GLuint)
{
    return reinterpret_cast<const GLubyte*>("");
}

GLuint APIENTRY ShimGetUniformBlockIndex(GLuint, const GLchar*)
{
    return GL_INVALID_INDEX;
}

void APIENTRY ShimMemoryBarrier(GLbitfield)
{
}

void APIENTRY ShimQueryCounter(GLuint, GLenum)
{
}

void APIENTRY ShimTexBuffer(GLenum, GLenum, GLuint)
{
}

void APIENTRY ShimTexImage1D(GLenum, GLint, GLint, GLsizei, GLint, GLenum, GLenum, const void*)
{
}

void APIENTRY ShimUniformBlockBinding(GLuint, GLuint, GLuint)
{
}

void APIENTRY ShimVertexAttrib4fv(GLuint, const GLfloat*)
{
}

void APIENTRY ShimVertexAttribDivisor(GLuint, GLuint)
{
}

void APIENTRY ShimVertexAttribIPointer(GLuint index, GLint size, GLenum type, GLsizei stride, const void* pointer)
{
    // The driver converts integer attributes to float; the PS4 shaders read them as float.
    PC_PS4_DRIVER(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)
    glVertexAttribPointer(index, size, type, GL_FALSE, stride, pointer);
}

#undef PC_PS4_DRIVER

struct Shim
{
    const char* name;
    void* function;
};

#define PC_PS4_SHIM(name) {"gl" #name, reinterpret_cast<void*>(&Shim##name)},
const Shim kShims[] = {PC_PS4_SHIM(BindBufferBase) PC_PS4_SHIM(BindBufferRange) PC_PS4_SHIM(BindImageTexture)
                           PC_PS4_SHIM(BlendFuncSeparatei) PC_PS4_SHIM(ClearBufferData) PC_PS4_SHIM(ClearBufferfi)
                               PC_PS4_SHIM(ClearBufferfv) PC_PS4_SHIM(ClearBufferiv) PC_PS4_SHIM(ClearBufferuiv)
                                   PC_PS4_SHIM(ClearDepth) PC_PS4_SHIM(ClearTexImage) PC_PS4_SHIM(Disablei)
                                       PC_PS4_SHIM(DispatchCompute) PC_PS4_SHIM(DrawElementsBaseVertex)
                                           PC_PS4_SHIM(GetActiveUniform) PC_PS4_SHIM(GetQueryObjectui64v)
                                               PC_PS4_SHIM(GetStringi) PC_PS4_SHIM(GetUniformBlockIndex)
                                                   PC_PS4_SHIM(MemoryBarrier) PC_PS4_SHIM(MultiDrawElementsBaseVertex)
                                                       PC_PS4_SHIM(QueryCounter) PC_PS4_SHIM(TexBuffer)
                                                           PC_PS4_SHIM(TexImage1D) PC_PS4_SHIM(UniformBlockBinding)
                                                               PC_PS4_SHIM(VertexAttrib4fv)
                                                                   PC_PS4_SHIM(VertexAttribDivisor)
                                                                       PC_PS4_SHIM(VertexAttribIPointer)};
#undef PC_PS4_SHIM
} // namespace

void* PcPs4GlShim(const char* name)
{
    for (const Shim& shim : kShims)
    {
        if (strcmp(shim.name, name) == 0)
            return shim.function;
    }
    return 0;
}

#endif // PC_PS4
