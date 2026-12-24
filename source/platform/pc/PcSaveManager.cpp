#include "platform/pc/PcSaveManager.hpp"

#include "platform/pc/PcAccount.hpp"
#include "platform/pc/PcMultiplayerMenu.hpp"
#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcPaths.hpp"

#include "game/core/L10N.hpp"

#include <stdio.h>
#include <sys/stat.h>

#include <string>
#include <vector>

static void* toolProcess = 0;

static bool IsFile(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

static std::string FindTool()
{
    const std::string folders[3] = {PcOsProgramFolder() + "SaveManager/", "SaveManager/", "../../tools/xbox-importer/"};
    for (int i = 0; i < 3; i++)
        if (IsFile(folders[i] + "save_importer.py"))
            return folders[i];
    return "";
}

bool PcSaveManagerFound()
{
    return !FindTool().empty();
}

void PcSaveManagerOpen(int pad)
{
    if (toolProcess != 0)
        return;
    const std::string folder = FindTool();
#ifdef _WIN32
    std::string python = folder + "python/pythonw.exe";
    if (!IsFile(python))
        python = "pythonw.exe";
#else
    std::string python = folder + "python/bin/python3";
    if (!IsFile(python))
        python = "python3";
#endif
    std::vector<std::string> command;
    command.push_back(python);
    command.push_back("-E");
    command.push_back("-s");
    command.push_back("-B");
    command.push_back(folder + "save_importer.py");
    command.push_back("--save-dir");
    command.push_back(PcSaveRoot() + "/80000001");
    command.push_back("--identity");
    command.push_back(PcIdentityPath());
    toolProcess = PcOsStartProgram(command);
    printf("[pc] save manager: %s %s\n", toolProcess != 0 ? "opened with" : "could not start", python.c_str());
    fflush(stdout);
    if (toolProcess == 0)
        PcShowAlertSoon(ePcString_SaveManager, ePcString_SaveManagerFailed, pad);
}

bool PcSaveManagerIsOpen()
{
    return toolProcess != 0;
}

bool PcSaveManagerClosed(int pad)
{
    int code = 0;
    if (toolProcess == 0 || PcOsProgramRunning(toolProcess, &code))
        return false;
    toolProcess = 0;
    printf("[pc] save manager: closed (%d)\n", code);
    fflush(stdout);
    if (code != 0)
        PcShowAlertSoon(ePcString_SaveManager, ePcString_SaveManagerFailed, pad);
    return true;
}
