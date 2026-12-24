#include "platform/pc/PcGlProbe.hpp"

#include "platform/pc/PcGl.hpp"
#include "platform/pc/PcOs.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

namespace
{
const int PROBE_SIZE = 64;

const char PROBE_VERTEX[] = "#version 330 core\n"
                            "layout(location = 0) in vec2 aCorner;\n"
                            "void main()\n"
                            "{\n"
                            "    gl_Position = vec4(aCorner * 2.0 - 1.0, 0.0, 1.0);\n"
                            "}\n";

const char PROBE_PIXEL[] = "#version 330 core\n"
                           "out vec4 oColour;\n"
                           "void main()\n"
                           "{\n"
                           "    oColour = vec4(0.25, 0.5, 0.75, 1.0);\n"
                           "}\n";

GLuint CompileProbeShader(GLenum type, const char* source, FILE* result)
{
    GLuint shader = PcGl::CreateShader(type);
    PcGl::ShaderSource(shader, 1, &source, 0);
    PcGl::CompileShader(shader);
    GLint compiled = 0;
    PcGl::GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled)
        fprintf(result, "a shader did not compile\n");
    return shader;
}

bool ProbeDraw(GLuint program, bool depth)
{
    GLuint texture = 0;
    GLuint depthBuffer = 0;
    GLuint framebuffer = 0;
    PcGl::GenTextures(1, &texture);
    PcGl::BindTexture(GL_TEXTURE_2D, texture);
    PcGl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, PROBE_SIZE, PROBE_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
    PcGl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    PcGl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    PcGl::GenFramebuffers(1, &framebuffer);
    PcGl::BindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    PcGl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    if (depth)
    {
        PcGl::GenRenderbuffers(1, &depthBuffer);
        PcGl::BindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
        PcGl::RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, PROBE_SIZE, PROBE_SIZE);
        PcGl::FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
    }
    PcGl::Viewport(0, 0, PROBE_SIZE, PROBE_SIZE);
    PcGl::ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    PcGl::Clear(GL_COLOR_BUFFER_BIT);
    PcGl::UseProgram(program);
    PcGl::DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    unsigned char pixel[4] = {0, 0, 0, 0};
    PcGl::PixelStorei(GL_PACK_ALIGNMENT, 1);
    PcGl::ReadPixels(PROBE_SIZE * 3 / 4, PROBE_SIZE * 3 / 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    PcGl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    PcGl::DeleteFramebuffers(1, &framebuffer);
    PcGl::DeleteTextures(1, &texture);
    return abs(pixel[0] - 64) <= 3 && abs(pixel[1] - 128) <= 3 && abs(pixel[2] - 191) <= 3;
}

struct ProbeSetting
{
    const char* name;
    const char* value;
};

const ProbeSetting PROBE_SETTINGS[] = {
    {"", ""},
    {"ZINK_DEBUG", "noshobj"},
    {"ZINK_DEBUG", "nobgc"},
    {"ZINK_DEBUG", "nopc"},
    {"ZINK_DEBUG", "gpl"},
    {"ZINK_DEBUG", "optimal_keys"},
    {"ZINK_DEBUG", "noopt"},
    {"ZINK_DEBUG", "norp"},
    {"ZINK_DEBUG", "rp"},
    {"ZINK_DEBUG", "noreorder"},
    {"ZINK_DEBUG", "sync"},
    {"ZINK_DEBUG", "flushsync"},
    {"ZINK_DEBUG", "compact"},
    {"ZINK_DEBUG", "noshobj,nobgc,nopc,norp,noreorder"},
    {"ZINK_DESCRIPTORS", "lazy"},
    {"ZINK_DESCRIPTORS", "db"},
    {"MESA_SHADER_CACHE_DISABLE", "true"},
    {"MESA_GL_VERSION_OVERRIDE", "3.3"},
};
const int PROBE_SETTING_COUNT = sizeof(PROBE_SETTINGS) / sizeof(PROBE_SETTINGS[0]);
const unsigned int PROBE_TIMEOUT_MILLISECONDS = 20000;
const unsigned int PROBE_POLL_MILLISECONDS = 100;
const int PROBE_MESA_LINES = 8;
const char PROBE_END_LINE[] = "end";

bool FileHasEndLine(const std::string& path)
{
    FILE* file = fopen(path.c_str(), "r");
    if (file == 0)
        return false;
    char line[512];
    bool found = false;
    while (fgets(line, sizeof(line), file) != 0)
    {
        line[strcspn(line, "\r\n")] = 0;
        if (strcmp(line, PROBE_END_LINE) == 0)
            found = true;
    }
    fclose(file);
    return found;
}

void PrintFileLines(const std::string& path, const char* prefix, int limit)
{
    FILE* file = fopen(path.c_str(), "r");
    if (file == 0)
        return;
    char line[512];
    int printed = 0;
    while (printed < limit && fgets(line, sizeof(line), file) != 0)
    {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 0 || strcmp(line, PROBE_END_LINE) == 0)
            continue;
        printf("%s%s\n", prefix, line);
        printed++;
    }
    fclose(file);
}
}

int PcGlProbeChild(const char* resultPath)
{
    FILE* result = fopen(resultPath, "w");
    if (result == 0)
        return 1;
    if (!PcOsWindowCreate(PROBE_SIZE, PROBE_SIZE, "Minecraft", false, false))
    {
        fprintf(result, "no OpenGL context: %s on desktop %s\n", PcOsWindowCreateFailure().c_str(),
                PcOsDesktopName().c_str());
        fprintf(result, "%s\n", PROBE_END_LINE);
        fclose(result);
        PcOsExitImmediately(1);
    }
    if (!PcGl::Load())
    {
        fprintf(result, "OpenGL functions are missing\n");
        fprintf(result, "%s\n", PROBE_END_LINE);
        fclose(result);
        PcOsExitImmediately(1);
    }
    fprintf(result, "%s / %s\n", reinterpret_cast<const char*>(PcGl::GetString(GL_RENDERER)),
            reinterpret_cast<const char*>(PcGl::GetString(GL_VERSION)));

    const float corners[8] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
    GLuint vertexArray = 0;
    GLuint cornerBuffer = 0;
    PcGl::GenVertexArrays(1, &vertexArray);
    PcGl::BindVertexArray(vertexArray);
    PcGl::GenBuffers(1, &cornerBuffer);
    PcGl::BindBuffer(GL_ARRAY_BUFFER, cornerBuffer);
    PcGl::BufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
    PcGl::EnableVertexAttribArray(0);
    PcGl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);

    GLuint program = PcGl::CreateProgram();
    PcGl::AttachShader(program, CompileProbeShader(GL_VERTEX_SHADER, PROBE_VERTEX, result));
    PcGl::AttachShader(program, CompileProbeShader(GL_FRAGMENT_SHADER, PROBE_PIXEL, result));
    PcGl::LinkProgram(program);
    GLint linked = 0;
    PcGl::GetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked)
        fprintf(result, "the program did not link\n");

    const bool colourOnly = ProbeDraw(program, false);
    const bool withDepth = ProbeDraw(program, true);
    fprintf(result, "on desktop %s, draw to a colour target %s, to a colour and depth target %s\n",
            PcOsDesktopName().c_str(), colourOnly ? "works" : "FAILED", withDepth ? "works" : "FAILED");
    fprintf(result, "%s\n", PROBE_END_LINE);
    fclose(result);
    PcOsExitImmediately(0);
}

void PcGlProbeRunAll()
{
    const std::string folder = PcOsProgramFolder();
    printf("[pc] gl: probing %d driver settings from desktop %s\n", PROBE_SETTING_COUNT, PcOsDesktopName().c_str());
    fflush(stdout);
    for (int i = 0; i < PROBE_SETTING_COUNT; i++)
    {
        const ProbeSetting& setting = PROBE_SETTINGS[i];
        char number[16];
        snprintf(number, sizeof(number), "%d", i);
        const std::string resultPath = folder + "gl-probe-" + number + ".txt";
        const std::string mesaPath = folder + "gl-probe-driver-" + number + ".txt";
        const std::string mesaHostPath = PcOsHostPath(mesaPath.c_str());
        const std::string arguments = "--gl-probe \"" + resultPath + "\"";
        remove(resultPath.c_str());
        remove(mesaPath.c_str());
        const char* variables[4];
        int variableCount = 0;
        if (!mesaHostPath.empty())
        {
            variables[variableCount * 2] = "MESA_LOG_FILE";
            variables[variableCount * 2 + 1] = mesaHostPath.c_str();
            variableCount++;
        }
        if (setting.name[0] != 0)
        {
            variables[variableCount * 2] = setting.name;
            variables[variableCount * 2 + 1] = setting.value;
            variableCount++;
        }
        const bool started = PcOsStartSelf(arguments.c_str(), variables, variableCount);
        bool ended = false;
        for (unsigned int waited = 0; started && !ended && waited < PROBE_TIMEOUT_MILLISECONDS;
             waited += PROBE_POLL_MILLISECONDS)
        {
            PcOsSleepMilliseconds(PROBE_POLL_MILLISECONDS);
            ended = FileHasEndLine(resultPath);
        }
        char prefix[128];
        if (setting.name[0] != 0)
            snprintf(prefix, sizeof(prefix), "[pc] gl: probe %s=%s: ", setting.name, setting.value);
        else
            snprintf(prefix, sizeof(prefix), "[pc] gl: probe with no setting: ");
        if (!started)
            printf("%sdid not start\n", prefix);
        else if (!ended)
            printf("%sdid not finish in %u s\n", prefix, PROBE_TIMEOUT_MILLISECONDS / 1000);
        PrintFileLines(resultPath, prefix, 4);
        PrintFileLines(mesaPath, "[pc] gl: probe driver message: ", PROBE_MESA_LINES);
        fflush(stdout);
        remove(resultPath.c_str());
        remove(mesaPath.c_str());
    }
}
