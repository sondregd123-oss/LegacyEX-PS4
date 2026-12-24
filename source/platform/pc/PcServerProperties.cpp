#include "platform/pc/PcServerProperties.hpp"

#include <cstdio>
#include <cstdlib>

namespace
{
enum PropertyKind
{
    ePropertyKind_Value,
    ePropertyKind_OptionalValue,
    ePropertyKind_OptionalNumber,
    ePropertyKind_Number,
    ePropertyKind_Flag,
    ePropertyKind_InvertedFlag,
    ePropertyKind_OnOff,
    ePropertyKind_GameMode,
    ePropertyKind_LevelType,
    ePropertyKind_WorldSize,
};

struct Property
{
    const char* key;
    const char* defaultValue;
    const char* option;
    PropertyKind kind;
    int minimum;
    int maximum;
    const char* comment;
};

const Property kProperties[] = {
    {"server-name", "Server", "--name", ePropertyKind_Value, 0, 0,
     "The server's name in the Join tab, shown as \"NAME (Server)\" (16 charcaters max)"},
    {"level-name", "world", "--world", ePropertyKind_Value, 0, 0,
     "The world to load, created when it does not exist yet"},
    {"level-seed", "", "--seed", ePropertyKind_OptionalNumber, 0, 0,
     "Seed of a new world (a whole number). Empty picks a random one."},
    {"level-type", "default", "--level-type", ePropertyKind_LevelType, 0, 0,
     "Type of a new world: default, flat, largeBiomes or amplified."},
    {"world-size", "large", "--world-size", ePropertyKind_WorldSize, 0, 0,
     "Size of a new world: classic, small, medium, large or massive (CANNOT BE DECREASED AFTERWARDS!)"},
    {"gamemode", "survival", "--creative", ePropertyKind_GameMode, 0, 0,
     "Game mode of a new world: survival Or creative"},
    {"lobby", "mclegacy.space", "--connect", ePropertyKind_OptionalValue, 0, 0,
     "The lobby that lists the server for players (host or host:port). Empty lists it nowhere, so players then join by address (server-port) or on the local network (lan)."},
    {"server-port", "25565", "--game-port", ePropertyKind_Number, 0, 65535,
     "TCP port for players who join by address or on the local network. 0 opens none, so players then come through the lobby only."},
    {"lan", "true", "--no-lan", ePropertyKind_InvertedFlag, 0, 0,
     "True shows the server to games on the same local network."},
    {"view-distance", "16", "--server-distance", ePropertyKind_Number, 2, 32,
     "Most chunks the server loads around each player (2-32)."},
    {"max-players", "64", "--max-players", ePropertyKind_Number, 1, 64,
     "Most players on the server at once (1-64)."},
    {"autosave-minutes", "15", "--save-minutes", ePropertyKind_Number, 1, 1440,
     "Minutes between automatic saves, keep in mind the world is also saved when the server stops too"},
    {"phantoms", "true", "--phantoms", ePropertyKind_OnOff, 0, 0,
     "True lets phantoms spawn over players who have not slept for three in-game days, big/long-term servers should definitely turn this off"},
};
const size_t kPropertyCount = sizeof(kProperties) / sizeof(kProperties[0]);

const char kFileHeader[] =
    "# Minecraft Legacy Edition dedicated server settings.\n"
    "# Lines starting with # are comments. Changes take effect at the next start.\n"
    "# An option given on the command line (see README.txt) wins over the setting here.\n";

std::string Trim(const std::string& text)
{
    const std::string::size_type first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return std::string();
    const std::string::size_type last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool WriteDefaults(const std::string& path)
{
    FILE* file = fopen(path.c_str(), "w");
    if (file == NULL)
        return false;
    fputs(kFileHeader, file);
    for (size_t index = 0; index < kPropertyCount; ++index)
        fprintf(file, "\n# %s\n%s=%s\n", kProperties[index].comment, kProperties[index].key,
                kProperties[index].defaultValue);
    return fclose(file) == 0;
}

const Property* FindProperty(const std::string& key)
{
    for (size_t index = 0; index < kPropertyCount; ++index)
        if (key == kProperties[index].key)
            return &kProperties[index];
    return NULL;
}

bool ParseBoolean(const std::string& value, bool* result)
{
    if (value == "true" || value == "on" || value == "yes" || value == "1")
        *result = true;
    else if (value == "false" || value == "off" || value == "no" || value == "0")
        *result = false;
    else
        return false;
    return true;
}

bool ParseNumber(const std::string& value, long long* result)
{
    if (value.empty())
        return false;
    char* end = NULL;
    *result = strtoll(value.c_str(), &end, 10);
    return *end == 0;
}

bool AppendOption(const Property& property, const std::string& value, std::vector<std::string>* arguments)
{
    bool enabled = false;
    long long number = 0;
    switch (property.kind)
    {
    case ePropertyKind_Value:
    case ePropertyKind_OptionalValue:
        if (value.empty())
            return property.kind == ePropertyKind_OptionalValue;
        arguments->push_back(property.option);
        arguments->push_back(value);
        return true;
    case ePropertyKind_OptionalNumber:
        if (value.empty())
            return true;
        if (!ParseNumber(value, &number))
            return false;
        arguments->push_back(property.option);
        arguments->push_back(value);
        return true;
    case ePropertyKind_WorldSize:
        if (value != "classic" && value != "small" && value != "medium" && value != "large" && value != "massive")
            return false;
        arguments->push_back(property.option);
        arguments->push_back(value);
        return true;
    case ePropertyKind_Number:
        if (!ParseNumber(value, &number) || number < property.minimum || number > property.maximum)
            return false;
        arguments->push_back(property.option);
        arguments->push_back(value);
        return true;
    case ePropertyKind_Flag:
    case ePropertyKind_InvertedFlag:
        if (!ParseBoolean(value, &enabled))
            return false;
        if (enabled == (property.kind == ePropertyKind_Flag))
            arguments->push_back(property.option);
        return true;
    case ePropertyKind_OnOff:
        if (!ParseBoolean(value, &enabled))
            return false;
        arguments->push_back(property.option);
        arguments->push_back(enabled ? "on" : "off");
        return true;
    case ePropertyKind_GameMode:
        if (value != "survival" && value != "creative")
            return false;
        if (value == "creative")
            arguments->push_back(property.option);
        return true;
    case ePropertyKind_LevelType:
        if (value.empty())
            return false;
        if (value != "default")
        {
            arguments->push_back(property.option);
            arguments->push_back(value);
        }
        return true;
    }
    return false;
}
}

bool PcServerPropertiesLoad(const std::string& path, std::vector<std::string>* arguments, bool* created)
{
    *created = false;
    std::string values[kPropertyCount];
    for (size_t index = 0; index < kPropertyCount; ++index)
        values[index] = kProperties[index].defaultValue;

    bool usable = true;
    FILE* file = fopen(path.c_str(), "r");
    if (file == NULL)
    {
        usable = WriteDefaults(path);
        *created = usable;
        if (usable)
            printf("[pc] server: wrote %s with the default settings\n", path.c_str());
        else
            fprintf(stderr, "[pc] server: cannot write %s; using the default settings\n", path.c_str());
    }
    else
    {
        char line[1024];
        for (int lineNumber = 1; fgets(line, sizeof(line), file) != NULL; ++lineNumber)
        {
            const std::string text = Trim(line);
            if (text.empty() || text[0] == '#' || text[0] == '!')
                continue;
            const std::string::size_type separator = text.find('=');
            const std::string key = Trim(text.substr(0, separator));
            const Property* property = FindProperty(key);
            if (separator == std::string::npos || property == NULL)
            {
                fprintf(stderr, "[pc] server: %s line %d: no setting called \"%s\"\n", path.c_str(), lineNumber,
                        key.c_str());
                continue;
            }
            values[property - kProperties] = Trim(text.substr(separator + 1));
        }
        fclose(file);
    }

    for (size_t index = 0; index < kPropertyCount; ++index)
    {
        const Property& property = kProperties[index];
        if (AppendOption(property, values[index], arguments))
            continue;
        fprintf(stderr, "[pc] server: %s: %s cannot be \"%s\"; using %s\n", path.c_str(), property.key,
                values[index].c_str(), property.defaultValue[0] != 0 ? property.defaultValue : "the default");
        AppendOption(property, property.defaultValue, arguments);
    }
    fflush(stdout);
    return usable;
}
