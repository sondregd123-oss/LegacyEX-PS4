#include "platform/pc/PcCommandParser.hpp"

#include "game/core/GameType.hpp"
#include "game/core/L10N.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/item/Item.hpp"
#include "game/server/MinecraftServer.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/server/ServerPlayerGameMode.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/generation/PlayerList.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <random>

#include <boost/pointer_cast.hpp>

namespace PcCommand
{

namespace
{
const int kMaxResults = INT_MAX;
const double kPi = 3.14159265358979323846;

const wchar_t kExpectedInteger[] = L"Expected integer";
const wchar_t kInvalidInteger[] = L"Invalid integer '%s'";
const wchar_t kExpectedLong[] = L"Expected long";
const wchar_t kInvalidLong[] = L"Invalid long '%s'";
const wchar_t kExpectedDouble[] = L"Expected double";
const wchar_t kInvalidDouble[] = L"Invalid double '%s'";
const wchar_t kExpectedFloat[] = L"Expected float";
const wchar_t kInvalidFloat[] = L"Invalid float '%s'";
const wchar_t kExpectedBoolean[] = L"Expected boolean";
const wchar_t kInvalidBoolean[] = L"Invalid boolean, expected 'true' or 'false' but found '%s'";
const wchar_t kExpectedStartOfQuote[] = L"Expected quote to start a string";
const wchar_t kExpectedEndOfQuote[] = L"Unclosed quoted string";
const wchar_t kInvalidEscape[] = L"Invalid escape sequence '\\%s' in quoted string";
const wchar_t kExpectedSymbol[] = L"Expected '%s'";
const wchar_t kIntegerTooLow[] = L"Integer must not be less than %s, found %s";
const wchar_t kIntegerTooHigh[] = L"Integer must not be more than %s, found %s";
const wchar_t kLiteralIncorrect[] = L"Expected literal %s";
const wchar_t kUnknownCommand[] = L"Unknown command";
const wchar_t kUnknownArgument[] = L"Incorrect argument for command";
const wchar_t kExpectedSeparator[] = L"Expected whitespace to end one argument, but found trailing data";

const wchar_t kMissingSelectorType[] = L"Missing selector type";
const wchar_t kUnknownSelectorType[] = L"Unknown selector type '%s'";
const wchar_t kInvalidNameOrUuid[] = L"Invalid name or UUID";
const wchar_t kUnknownOption[] = L"Unknown option '%s'";
const wchar_t kInapplicableOption[] = L"Option '%s' isn't applicable here";
const wchar_t kExpectedOptionValue[] = L"Expected value for option '%s'";
const wchar_t kExpectedEndOfOptions[] = L"Expected end of options";
const wchar_t kDistanceNegative[] = L"Distance cannot be negative";
const wchar_t kLevelNegative[] = L"Level shouldn't be negative";
const wchar_t kLimitTooSmall[] = L"Limit must be at least 1";
const wchar_t kUnknownSort[] = L"Invalid or unknown sort type '%s'";
const wchar_t kUnknownGameMode[] = L"Invalid or unknown game mode '%s'";
const wchar_t kUnknownEntityType[] = L"Invalid or unknown entity type '%s'";
const wchar_t kSelectorNotAllowed[] = L"Selector not allowed";
const wchar_t kRangeEmpty[] = L"Expected value or range of values";
const wchar_t kRangeSwapped[] = L"Min cannot be bigger than max";
const wchar_t kTooManyEntities[] = L"Only one entity is allowed, but the provided selector allows more than one";
const wchar_t kTooManyPlayers[] = L"Only one player is allowed, but the provided selector allows more than one";
const wchar_t kOnlyPlayers[] =
    L"Only players may be affected by this command, but the provided selector includes entities";
const wchar_t kNoEntityFound[] = L"No entity was found";
const wchar_t kNoPlayerFound[] = L"No player was found";

const wchar_t kExpectedCoordinate[] = L"Expected a coordinate";
const wchar_t kExpectedBlockPosition[] = L"Expected a block position";
const wchar_t kMixedCoordinates[] = L"Cannot mix world & local coordinates (everything must either use ^ or not)";
const wchar_t kIncomplete3[] = L"Incomplete (expected 3 coordinates)";
const wchar_t kIncomplete2[] = L"Incomplete (expected 2 coordinates)";
const wchar_t kInvalidUnit[] = L"Invalid unit";
const wchar_t kInvalidTickCount[] = L"Tick count must be non-negative";
const wchar_t kUnknownItem[] = L"Unknown item '%s'";

bool IsWhitespace(wchar_t character)
{
    return character == L' ' || character == L'\t' || character == L'\n' || character == L'\r' || character == L'\f'
           || character == 0x0B;
}

bool ParseWholeLong(const std::wstring& text, long long minimum, long long maximum, long long* value)
{
    if (text.empty())
        return false;
    size_t index = 0;
    bool negative = false;
    if (text[0] == L'-')
    {
        negative = true;
        index = 1;
    }
    if (index >= text.size())
        return false;
    unsigned long long magnitude = 0;
    for (; index < text.size(); ++index)
    {
        if (text[index] < L'0' || text[index] > L'9')
            return false;
        magnitude = magnitude * 10 + static_cast<unsigned long long>(text[index] - L'0');
        if (magnitude > 9223372036854775808ULL)
            return false;
    }
    long long result;
    if (negative)
        result = magnitude == 9223372036854775808ULL ? LLONG_MIN : -static_cast<long long>(magnitude);
    else if (magnitude > static_cast<unsigned long long>(LLONG_MAX))
        return false;
    else
        result = static_cast<long long>(magnitude);
    if (result < minimum || result > maximum)
        return false;
    *value = result;
    return true;
}

bool ParseWholeDouble(const std::wstring& text, double* value)
{
    if (text.empty())
        return false;
    const std::string narrow = NarrowUtf8(text);
    bool hasDigit = false;
    for (size_t index = 0; index < narrow.size(); ++index)
        if (narrow[index] >= '0' && narrow[index] <= '9')
            hasDigit = true;
    if (!hasDigit)
        return false;
    char* end = NULL;
    const double result = strtod(narrow.c_str(), &end);
    if (end == NULL || *end != 0)
        return false;
    *value = result;
    return true;
}

std::wstring CharacterText(wchar_t character)
{
    return std::wstring(1, character);
}

bool IsAllowedInResourceLocation(wchar_t character)
{
    return (character >= L'0' && character <= L'9') || (character >= L'a' && character <= L'z') || character == L'_'
           || character == L':' || character == L'/' || character == L'.' || character == L'-';
}

std::wstring ReadResourceLocation(StringReader& reader)
{
    const int start = reader.getCursor();
    while (reader.canRead() && IsAllowedInResourceLocation(reader.peek()))
        reader.skip();
    return reader.getString().substr(start, reader.getCursor() - start);
}

std::wstring NamespacedText(const std::wstring& location)
{
    if (location.find(L':') == std::wstring::npos)
        return L"minecraft:" + location;
    if (location[0] == L':')
        return L"minecraft" + location;
    return location;
}

std::wstring LowerText(const std::wstring& text)
{
    std::wstring result = text;
    for (size_t index = 0; index < result.size(); ++index)
        if (result[index] >= L'A' && result[index] <= L'Z')
            result[index] = static_cast<wchar_t>(result[index] + 32);
    return result;
}

bool SameTextIgnoringCase(const std::wstring& first, const std::wstring& second)
{
    return LowerText(first) == LowerText(second);
}

double DistanceSquared(const boost::shared_ptr<Entity>& entity, const Vec3d& position)
{
    const double dx = entity->mX - position.x;
    const double dy = entity->mY - position.y;
    const double dz = entity->mZ - position.z;
    return dx * dx + dy * dy + dz * dz;
}

ServerLevel* SourceLevel(const CommandSource& source)
{
    if (gMinecraftServer == NULL)
        return NULL;
    return gMinecraftServer->getLevel(source.dimension);
}

boost::shared_ptr<ServerPlayer> FindOnlinePlayer(const std::wstring& name)
{
    if (gMinecraftServer == NULL || gMinecraftServer->getPlayers() == NULL)
        return boost::shared_ptr<ServerPlayer>();
    std::vector<boost::shared_ptr<ServerPlayer> >* players = gMinecraftServer->getPlayers()->getPlayers();
    for (size_t index = 0; index < players->size(); ++index)
    {
        boost::shared_ptr<ServerPlayer> player = players->at(index);
        if (player && !player->mHiddenHost && SameTextIgnoringCase(player->getName(), name))
            return player;
    }
    return boost::shared_ptr<ServerPlayer>();
}

bool ReadRangeNumber(StringReader& reader, bool* present, double* value, CommandError* error)
{
    const int start = reader.getCursor();
    while (reader.canRead())
    {
        const wchar_t character = reader.peek();
        const bool allowed = (character >= L'0' && character <= L'9') || character == L'-'
                             || (character == L'.' && !(reader.canRead(2) && reader.peek(1) == L'.'));
        if (!allowed)
            break;
        reader.skip();
    }
    const std::wstring text = reader.getString().substr(start, reader.getCursor() - start);
    if (text.empty())
    {
        *present = false;
        return true;
    }
    if (!ParseWholeDouble(text, value))
    {
        *error = reader.errorHere(Translate(kInvalidDouble, text));
        return false;
    }
    *present = true;
    return true;
}

bool ReadRange(StringReader& reader, DoubleRange* range, CommandError* error)
{
    if (!reader.canRead())
    {
        *error = reader.errorHere(kRangeEmpty);
        return false;
    }
    const int start = reader.getCursor();
    range->hasMinimum = false;
    range->hasMaximum = false;
    if (!ReadRangeNumber(reader, &range->hasMinimum, &range->minimum, error))
    {
        error->cursor = start;
        reader.setCursor(start);
        return false;
    }
    if (reader.canRead(2) && reader.peek() == L'.' && reader.peek(1) == L'.')
    {
        reader.skip();
        reader.skip();
        if (!ReadRangeNumber(reader, &range->hasMaximum, &range->maximum, error))
        {
            error->cursor = start;
            reader.setCursor(start);
            return false;
        }
    }
    else
    {
        range->hasMaximum = range->hasMinimum;
        range->maximum = range->minimum;
    }
    if (!range->hasMinimum && !range->hasMaximum)
    {
        *error = reader.errorHere(kRangeEmpty);
        error->cursor = start;
        reader.setCursor(start);
        return false;
    }
    if (range->hasMinimum && range->hasMaximum && range->minimum > range->maximum)
    {
        reader.setCursor(start);
        *error = reader.errorHere(kRangeSwapped);
        return false;
    }
    return true;
}

bool ShouldInvertValue(StringReader& reader)
{
    reader.skipWhitespace();
    if (reader.canRead() && reader.peek() == L'!')
    {
        reader.skip();
        reader.skipWhitespace();
        return true;
    }
    return false;
}

struct SelectorParseState
{
    bool limited;
    bool sorted;
    bool typeLimited;
    bool typeLimitedInversely;
    bool hasNameEquals;
    bool hasNameNotEquals;
    bool hasGameModeEquals;
    bool hasGameModeNotEquals;
};

bool ParseSelectorOption(StringReader& reader, EntitySelector* selector, SelectorParseState* state,
                         const std::wstring& option, int optionStart, CommandError* error)
{
    if (option == L"name")
    {
        const int start = reader.getCursor();
        const bool inverted = ShouldInvertValue(reader);
        std::wstring value;
        if (!reader.readString(&value, error))
            return false;
        if (state->hasNameNotEquals && !inverted)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kInapplicableOption, L"name"));
            return false;
        }
        if (inverted)
            state->hasNameNotEquals = true;
        else
            state->hasNameEquals = true;
        selector->hasName = true;
        selector->nameInverted = inverted;
        selector->name = value;
        return true;
    }
    if (option == L"distance")
    {
        const int start = reader.getCursor();
        DoubleRange range;
        if (!ReadRange(reader, &range, error))
            return false;
        if ((range.hasMinimum && range.minimum < 0.0) || (range.hasMaximum && range.maximum < 0.0))
        {
            reader.setCursor(start);
            *error = reader.errorHere(kDistanceNegative);
            return false;
        }
        selector->hasDistance = true;
        selector->distance = range;
        selector->worldLimited = true;
        return true;
    }
    if (option == L"level")
    {
        const int start = reader.getCursor();
        DoubleRange range;
        if (!ReadRange(reader, &range, error))
            return false;
        if ((range.hasMinimum && range.minimum < 0.0) || (range.hasMaximum && range.maximum < 0.0))
        {
            reader.setCursor(start);
            *error = reader.errorHere(kLevelNegative);
            return false;
        }
        selector->hasLevel = true;
        selector->level = range;
        selector->includesEntities = false;
        return true;
    }
    if (option == L"x" || option == L"y" || option == L"z")
    {
        double value;
        if (!reader.readDouble(&value, error))
            return false;
        if (option == L"x")
        {
            selector->hasX = true;
            selector->x = value;
        }
        else if (option == L"y")
        {
            selector->hasY = true;
            selector->y = value;
        }
        else
        {
            selector->hasZ = true;
            selector->z = value;
        }
        selector->worldLimited = true;
        return true;
    }
    if (option == L"limit")
    {
        const int start = reader.getCursor();
        int value;
        if (!reader.readInt(&value, error))
            return false;
        if (value < 1)
        {
            reader.setCursor(start);
            *error = reader.errorHere(kLimitTooSmall);
            return false;
        }
        selector->maxResults = value;
        state->limited = true;
        return true;
    }
    if (option == L"sort")
    {
        const int start = reader.getCursor();
        const std::wstring value = reader.readUnquotedString();
        if (value == L"nearest")
            selector->sort = EntitySelector::kSortNearest;
        else if (value == L"furthest")
            selector->sort = EntitySelector::kSortFurthest;
        else if (value == L"random")
            selector->sort = EntitySelector::kSortRandom;
        else if (value == L"arbitrary")
            selector->sort = EntitySelector::kSortArbitrary;
        else
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kUnknownSort, value));
            return false;
        }
        state->sorted = true;
        return true;
    }
    if (option == L"gamemode")
    {
        const int start = reader.getCursor();
        const bool inverted = ShouldInvertValue(reader);
        if (state->hasGameModeNotEquals && !inverted)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kInapplicableOption, L"gamemode"));
            return false;
        }
        const std::wstring value = reader.readUnquotedString();
        int mode = -1;
        if (value == L"survival")
            mode = 0;
        else if (value == L"creative")
            mode = 1;
        else if (value == L"adventure")
            mode = 2;
        else if (value == L"spectator")
            mode = 3;
        if (mode < 0)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kUnknownGameMode, value));
            return false;
        }
        if (inverted)
            state->hasGameModeNotEquals = true;
        else
            state->hasGameModeEquals = true;
        selector->hasGameMode = true;
        selector->gameModeInverted = inverted;
        selector->gameMode = mode;
        selector->includesEntities = false;
        return true;
    }
    if (option == L"type")
    {
        const int start = reader.getCursor();
        const bool inverted = ShouldInvertValue(reader);
        if (state->typeLimitedInversely && !inverted)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kInapplicableOption, L"type"));
            return false;
        }
        const std::wstring type = NamespacedText(ReadResourceLocation(reader));
        const bool isPlayer = type == L"minecraft:player";
        if (!isPlayer && !EntityIO::isValidEntityType(ResourceLocation(type)))
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kUnknownEntityType, type));
            return false;
        }
        if (isPlayer && !inverted)
            selector->includesEntities = false;
        if (inverted)
            state->typeLimitedInversely = true;
        else
            state->typeLimited = true;
        selector->hasType = true;
        selector->typeInverted = inverted;
        selector->type = type;
        return true;
    }
    reader.setCursor(optionStart);
    *error = reader.errorHere(Translate(kUnknownOption, option));
    return false;
}

bool OptionApplicable(const std::wstring& option, const EntitySelector& selector, const SelectorParseState& state)
{
    if (option == L"name")
        return !state.hasNameEquals;
    if (option == L"distance")
        return !selector.hasDistance;
    if (option == L"level")
        return !selector.hasLevel;
    if (option == L"x")
        return !selector.hasX;
    if (option == L"y")
        return !selector.hasY;
    if (option == L"z")
        return !selector.hasZ;
    if (option == L"limit")
        return !selector.currentEntity && !state.limited;
    if (option == L"sort")
        return !selector.currentEntity && !state.sorted;
    if (option == L"gamemode")
        return !state.hasGameModeEquals;
    if (option == L"type")
        return !state.typeLimited;
    return true;
}

bool IsKnownOption(const std::wstring& option)
{
    return option == L"name" || option == L"distance" || option == L"level" || option == L"x" || option == L"y"
           || option == L"z" || option == L"limit" || option == L"sort" || option == L"gamemode" || option == L"type";
}

bool ParseSelectorOptions(StringReader& reader, EntitySelector* selector, SelectorParseState* state,
                          CommandError* error)
{
    reader.skipWhitespace();
    while (reader.canRead() && reader.peek() != L']')
    {
        reader.skipWhitespace();
        const int optionStart = reader.getCursor();
        std::wstring option;
        if (!reader.readString(&option, error))
            return false;
        if (!IsKnownOption(option))
        {
            reader.setCursor(optionStart);
            *error = reader.errorHere(Translate(kUnknownOption, option));
            return false;
        }
        if (!OptionApplicable(option, *selector, *state))
        {
            *error = reader.errorHere(Translate(kInapplicableOption, option));
            return false;
        }
        reader.skipWhitespace();
        if (!reader.canRead() || reader.peek() != L'=')
        {
            reader.setCursor(optionStart);
            *error = reader.errorHere(Translate(kExpectedOptionValue, option));
            return false;
        }
        reader.skip();
        reader.skipWhitespace();
        if (!ParseSelectorOption(reader, selector, state, option, optionStart, error))
            return false;
        reader.skipWhitespace();
        if (reader.canRead())
        {
            if (reader.peek() != L',')
            {
                if (reader.peek() != L']')
                {
                    *error = reader.errorHere(kExpectedEndOfOptions);
                    return false;
                }
                break;
            }
            reader.skip();
        }
    }
    if (!reader.canRead())
    {
        *error = reader.errorHere(kExpectedEndOfOptions);
        return false;
    }
    reader.skip();
    return true;
}

bool EntityMatches(const EntitySelector& selector, const boost::shared_ptr<Entity>& entity, const Vec3d& position)
{
    if (!entity || entity->mRemoved)
        return false;
    boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(entity);
    if (player && player->mHiddenHost)
        return false;
    if (!selector.includesEntities && !player)
        return false;
    if (selector.hasType)
    {
        const bool isType = selector.type == L"minecraft:player"
                                ? static_cast<bool>(player)
                                : (!player && EntityIO::isEntityOfType(entity, ResourceLocation(selector.type)));
        if (isType == selector.typeInverted)
            return false;
    }
    if (selector.hasName && (entity->getName() == selector.name) == selector.nameInverted)
        return false;
    if (selector.hasDistance)
    {
        const double distance = std::sqrt(DistanceSquared(entity, position));
        if (!selector.distance.matches(distance))
            return false;
    }
    if (selector.hasLevel && (!player || !selector.level.matches(static_cast<double>(player->mExperienceLevel))))
        return false;
    if (selector.hasGameMode)
    {
        if (!player || player->mGameMode == NULL || player->mGameMode->GetGameType() == NULL)
            return false;
        const bool same = player->mGameMode->GetGameType()->getId() == selector.gameMode;
        if (same == selector.gameModeInverted)
            return false;
    }
    return true;
}

Vec3d SelectorPosition(const EntitySelector& selector, const CommandSource& source)
{
    Vec3d position = source.position;
    if (selector.hasX)
        position.x = selector.x;
    if (selector.hasY)
        position.y = selector.y;
    if (selector.hasZ)
        position.z = selector.z;
    return position;
}

template <typename T>
void SortAndLimit(const EntitySelector& selector, const Vec3d& position, std::vector<boost::shared_ptr<T> >* entities)
{
    if (entities->size() > 1)
    {
        switch (selector.sort)
        {
        case EntitySelector::kSortNearest:
            std::stable_sort(entities->begin(), entities->end(),
                             [&position](const boost::shared_ptr<T>& first, const boost::shared_ptr<T>& second) {
                                 return DistanceSquared(first, position) < DistanceSquared(second, position);
                             });
            break;
        case EntitySelector::kSortFurthest:
            std::stable_sort(entities->begin(), entities->end(),
                             [&position](const boost::shared_ptr<T>& first, const boost::shared_ptr<T>& second) {
                                 return DistanceSquared(first, position) > DistanceSquared(second, position);
                             });
            break;
        case EntitySelector::kSortRandom:
        {
            std::random_device device;
            std::mt19937 generator(device());
            std::shuffle(entities->begin(), entities->end(), generator);
            break;
        }
        default:
            break;
        }
    }
    if (static_cast<int>(entities->size()) > selector.maxResults)
        entities->resize(static_cast<size_t>(selector.maxResults));
}

void ApplyCoordinate(bool relative, double value, double origin, double* result)
{
    *result = relative ? origin + value : value;
}

bool ParseWorldCoordinate(StringReader& reader, bool centerCorrect, bool integer, bool* relative, double* value,
                          CommandError* error)
{
    if (reader.canRead() && reader.peek() == L'^')
    {
        *error = reader.errorHere(kMixedCoordinates);
        return false;
    }
    if (!reader.canRead())
    {
        *error = reader.errorHere(integer ? kExpectedBlockPosition : kExpectedCoordinate);
        return false;
    }
    *relative = false;
    if (reader.peek() == L'~')
    {
        *relative = true;
        reader.skip();
    }
    const int start = reader.getCursor();
    *value = 0.0;
    if (reader.canRead() && reader.peek() != L' ')
    {
        if (integer && !*relative)
        {
            int whole;
            if (!reader.readInt(&whole, error))
                return false;
            *value = static_cast<double>(whole);
        }
        else if (!reader.readDouble(value, error))
            return false;
    }
    if (integer)
        return true;
    const std::wstring text = reader.getString().substr(start, reader.getCursor() - start);
    if (*relative && text.empty())
        return true;
    if (text.find(L'.') == std::wstring::npos && !*relative && centerCorrect)
        *value += 0.5;
    return true;
}

bool ParseLocalCoordinate(StringReader& reader, int start, double* value, CommandError* error)
{
    if (!reader.canRead())
    {
        *error = reader.errorHere(kExpectedCoordinate);
        return false;
    }
    if (reader.peek() != L'^')
    {
        reader.setCursor(start);
        *error = reader.errorHere(kMixedCoordinates);
        return false;
    }
    reader.skip();
    *value = 0.0;
    if (reader.canRead() && reader.peek() != L' ')
        return reader.readDouble(value, error);
    return true;
}

bool ParseCoordinates(StringReader& reader, bool integer, Coordinates* result, CommandError* error)
{
    const int start = reader.getCursor();
    result->count = 3;
    if (reader.canRead() && reader.peek() == L'^')
    {
        result->local = true;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (axis > 0)
            {
                if (!reader.canRead() || reader.peek() != L' ')
                {
                    reader.setCursor(start);
                    *error = reader.errorHere(kIncomplete3);
                    return false;
                }
                reader.skip();
            }
            result->relative[axis] = true;
            if (!ParseLocalCoordinate(reader, start, &result->value[axis], error))
                return false;
        }
        return true;
    }
    result->local = false;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (axis > 0)
        {
            if (!reader.canRead() || reader.peek() != L' ')
            {
                reader.setCursor(start);
                *error = reader.errorHere(kIncomplete3);
                return false;
            }
            reader.skip();
        }
        if (!ParseWorldCoordinate(reader, axis != 1, integer, &result->relative[axis], &result->value[axis], error))
            return false;
    }
    return true;
}

class IntegerArgumentType : public ArgumentType
{
public:
    IntegerArgumentType(int minimum, int maximum) : m_minimum(minimum), m_maximum(maximum) {}

    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        const int start = reader.getCursor();
        int value;
        if (!reader.readInt(&value, error))
            return false;
        if (value < m_minimum)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kIntegerTooLow, IntegerText(m_minimum), IntegerText(value)));
            return false;
        }
        if (value > m_maximum)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kIntegerTooHigh, IntegerText(m_maximum), IntegerText(value)));
            return false;
        }
        result->integer = value;
        return true;
    }

private:
    int m_minimum;
    int m_maximum;
};

class BoolArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        return reader.readBoolean(&result->boolean, error);
    }
};

class WordArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError*) const
    {
        result->text = reader.readUnquotedString();
        return true;
    }
};

class GreedyStringArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError*) const
    {
        result->text = reader.getRemaining();
        reader.setCursor(reader.getTotalLength());
        return true;
    }
};

class MessageArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        const int start = reader.getCursor();
        result->text = reader.getRemaining();
        while (reader.canRead())
        {
            if (reader.peek() != L'@')
            {
                reader.skip();
                continue;
            }
            const int selectorStart = reader.getCursor();
            EntitySelector selector;
            CommandError selectorError;
            if (!ParseEntitySelector(reader, &selector, &selectorError))
            {
                if (selectorError.message == kMissingSelectorType
                    || selectorError.message.compare(0, 23, L"Unknown selector type '") == 0)
                {
                    reader.setCursor(selectorStart + 1);
                    continue;
                }
                *error = selectorError;
                return false;
            }
            result->partStarts.push_back(selectorStart - start);
            result->partEnds.push_back(reader.getCursor() - start);
            result->partSelectors.push_back(selector);
        }
        return true;
    }
};

class EntityArgumentType : public ArgumentType
{
public:
    EntityArgumentType(bool single, bool playersOnly) : m_single(single), m_playersOnly(playersOnly) {}

    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        if (!ParseEntitySelector(reader, &result->selector, error))
            return false;
        if (result->selector.maxResults > 1 && m_single)
        {
            reader.setCursor(0);
            *error = reader.errorHere(m_playersOnly ? kTooManyPlayers : kTooManyEntities);
            return false;
        }
        if (result->selector.includesEntities && m_playersOnly && !result->selector.currentEntity)
        {
            reader.setCursor(0);
            *error = reader.errorHere(kOnlyPlayers);
            return false;
        }
        return true;
    }

private:
    bool m_single;
    bool m_playersOnly;
};

class GameProfileArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        if (reader.canRead() && reader.peek() == L'@')
        {
            if (!ParseEntitySelector(reader, &result->selector, error))
                return false;
            if (result->selector.includesEntities)
            {
                *error = MakeError(kOnlyPlayers);
                return false;
            }
            result->text.clear();
            return true;
        }
        const int start = reader.getCursor();
        while (reader.canRead() && reader.peek() != L' ')
            reader.skip();
        result->text = reader.getString().substr(start, reader.getCursor() - start);
        return true;
    }
};

class Vec3ArgumentType : public ArgumentType
{
public:
    explicit Vec3ArgumentType(bool integer) : m_integer(integer) {}

    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        return ParseCoordinates(reader, m_integer, &result->coordinates, error);
    }

private:
    bool m_integer;
};

class RotationArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        const int start = reader.getCursor();
        if (!reader.canRead())
        {
            *error = reader.errorHere(kIncomplete2);
            return false;
        }
        Coordinates& coordinates = result->coordinates;
        coordinates.local = false;
        coordinates.count = 2;
        if (!ParseWorldCoordinate(reader, false, false, &coordinates.relative[0], &coordinates.value[0], error))
            return false;
        if (!reader.canRead() || reader.peek() != L' ')
        {
            reader.setCursor(start);
            *error = reader.errorHere(kIncomplete2);
            return false;
        }
        reader.skip();
        if (!ParseWorldCoordinate(reader, false, false, &coordinates.relative[1], &coordinates.value[1], error))
            return false;
        coordinates.relative[2] = true;
        coordinates.value[2] = 0.0;
        return true;
    }
};

class TimeArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        float value;
        if (!reader.readFloat(&value, error))
            return false;
        const std::wstring unit = reader.readUnquotedString();
        int ticksPerUnit = 0;
        if (unit.empty() || unit == L"t")
            ticksPerUnit = 1;
        else if (unit == L"s")
            ticksPerUnit = 20;
        else if (unit == L"d")
            ticksPerUnit = 24000;
        if (ticksPerUnit == 0)
        {
            *error = MakeError(kInvalidUnit);
            return false;
        }
        const int ticks = static_cast<int>(std::floor(value * static_cast<float>(ticksPerUnit) + 0.5f));
        if (ticks < 0)
        {
            *error = MakeError(kInvalidTickCount);
            return false;
        }
        result->integer = ticks;
        return true;
    }
};

class ItemArgumentType : public ArgumentType
{
public:
    bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const
    {
        const int start = reader.getCursor();
        const std::wstring location = NamespacedText(ReadResourceLocation(reader));
        const bool known = location.find(L':') == location.rfind(L':')
                           && Item::itemRegistry.containsKey(ResourceLocation(location));
        if (!known || Item::byString(location) == NULL)
        {
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kUnknownItem, location));
            return false;
        }
        result->text = location;
        return true;
    }
};
}

CommandError MakeError(const std::wstring& message)
{
    CommandError error;
    error.message = message;
    error.hasContext = false;
    error.cursor = -1;
    return error;
}

std::wstring Translate(const std::wstring& pattern, const std::vector<std::wstring>& arguments)
{
    std::wstring result;
    size_t next = 0;
    for (size_t index = 0; index < pattern.size(); ++index)
    {
        if (pattern[index] == L'%' && index + 1 < pattern.size() && pattern[index + 1] == L's')
        {
            if (next < arguments.size())
                result += arguments[next];
            ++next;
            ++index;
        }
        else
            result += pattern[index];
    }
    return result;
}

std::wstring Translate(const std::wstring& pattern)
{
    return Translate(pattern, std::vector<std::wstring>());
}

std::wstring Translate(const std::wstring& pattern, const std::wstring& first)
{
    std::vector<std::wstring> arguments;
    arguments.push_back(first);
    return Translate(pattern, arguments);
}

std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second)
{
    std::vector<std::wstring> arguments;
    arguments.push_back(first);
    arguments.push_back(second);
    return Translate(pattern, arguments);
}

std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second,
                       const std::wstring& third)
{
    std::vector<std::wstring> arguments;
    arguments.push_back(first);
    arguments.push_back(second);
    arguments.push_back(third);
    return Translate(pattern, arguments);
}

std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second,
                       const std::wstring& third, const std::wstring& fourth)
{
    std::vector<std::wstring> arguments;
    arguments.push_back(first);
    arguments.push_back(second);
    arguments.push_back(third);
    arguments.push_back(fourth);
    return Translate(pattern, arguments);
}

std::wstring WidenAscii(const std::string& text)
{
    std::wstring result;
    result.reserve(text.size());
    for (size_t index = 0; index < text.size(); ++index)
        result += static_cast<wchar_t>(static_cast<unsigned char>(text[index]));
    return result;
}

std::string NarrowUtf8(const std::wstring& text)
{
    std::string result;
    for (size_t index = 0; index < text.size(); ++index)
    {
        const unsigned int code = static_cast<unsigned int>(text[index]) & 0xFFFF;
        if (code < 0x80)
            result += static_cast<char>(code);
        else if (code < 0x800)
        {
            result += static_cast<char>(0xC0 | (code >> 6));
            result += static_cast<char>(0x80 | (code & 0x3F));
        }
        else
        {
            result += static_cast<char>(0xE0 | (code >> 12));
            result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
            result += static_cast<char>(0x80 | (code & 0x3F));
        }
    }
    return result;
}

std::wstring WidenUtf8(const std::string& text)
{
    std::wstring result;
    for (size_t index = 0; index < text.size();)
    {
        const unsigned char lead = static_cast<unsigned char>(text[index]);
        unsigned int code = lead;
        size_t length = 1;
        if (lead >= 0xE0 && index + 2 < text.size())
        {
            code = ((lead & 0x0Fu) << 12) | ((static_cast<unsigned char>(text[index + 1]) & 0x3Fu) << 6)
                   | (static_cast<unsigned char>(text[index + 2]) & 0x3Fu);
            length = lead >= 0xF0 ? 4 : 3;
        }
        else if (lead >= 0xC0 && index + 1 < text.size())
        {
            code = ((lead & 0x1Fu) << 6) | (static_cast<unsigned char>(text[index + 1]) & 0x3Fu);
            length = 2;
        }
        result += length == 4 ? L'?' : static_cast<wchar_t>(code);
        index += length;
    }
    return result;
}

std::wstring IntegerText(long long value)
{
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%lld", value);
    return WidenAscii(buffer);
}

std::wstring JavaDoubleText(double value)
{
    if (value != value)
        return L"NaN";
    if (std::isinf(value))
        return value > 0 ? L"Infinity" : L"-Infinity";
    if (value == 0.0)
        return std::signbit(value) ? L"-0.0" : L"0.0";

    char buffer[64];
    for (int precision = 1; precision <= 17; ++precision)
    {
        snprintf(buffer, sizeof(buffer), "%.*e", precision - 1, value);
        if (strtod(buffer, NULL) == value)
            break;
    }
    std::string text(buffer);
    std::string sign;
    if (text[0] == '-')
    {
        sign = "-";
        text = text.substr(1);
    }
    const size_t exponentAt = text.find('e');
    const int exponent = atoi(text.c_str() + exponentAt + 1);
    std::string digits;
    for (size_t index = 0; index < exponentAt; ++index)
        if (text[index] != '.')
            digits += text[index];
    while (digits.size() > 1 && digits[digits.size() - 1] == '0')
        digits.erase(digits.size() - 1);

    const double magnitude = std::fabs(value);
    std::string result;
    if (magnitude >= 1e-3 && magnitude < 1e7)
    {
        if (exponent >= 0)
        {
            std::string whole = digits.substr(0, std::min(digits.size(), static_cast<size_t>(exponent + 1)));
            while (static_cast<int>(whole.size()) < exponent + 1)
                whole += '0';
            std::string fraction = static_cast<int>(digits.size()) > exponent + 1
                                       ? digits.substr(static_cast<size_t>(exponent + 1))
                                       : "0";
            result = whole + "." + fraction;
        }
        else
            result = "0." + std::string(static_cast<size_t>(-exponent - 1), '0') + digits;
    }
    else
    {
        result = digits.substr(0, 1) + "." + (digits.size() > 1 ? digits.substr(1) : "0") + "E";
        snprintf(buffer, sizeof(buffer), "%d", exponent);
        result += buffer;
    }
    return WidenAscii(sign + result);
}

StringReader::StringReader(const std::wstring& text) : m_string(text), m_cursor(0)
{
}

const std::wstring& StringReader::getString() const
{
    return m_string;
}

int StringReader::getCursor() const
{
    return m_cursor;
}

void StringReader::setCursor(int cursor)
{
    m_cursor = cursor;
}

int StringReader::getTotalLength() const
{
    return static_cast<int>(m_string.size());
}

bool StringReader::canRead(int length) const
{
    return m_cursor + length <= static_cast<int>(m_string.size());
}

wchar_t StringReader::peek(int offset) const
{
    return m_string[static_cast<size_t>(m_cursor + offset)];
}

wchar_t StringReader::read()
{
    return m_string[static_cast<size_t>(m_cursor++)];
}

void StringReader::skip()
{
    ++m_cursor;
}

void StringReader::skipWhitespace()
{
    while (canRead() && IsWhitespace(peek()))
        skip();
}

std::wstring StringReader::getRemaining() const
{
    return m_string.substr(static_cast<size_t>(m_cursor));
}

CommandError StringReader::errorHere(const std::wstring& message) const
{
    CommandError error;
    error.message = message;
    error.hasContext = true;
    error.input = m_string;
    error.cursor = m_cursor;
    return error;
}

bool StringReader::isAllowedNumber(wchar_t character)
{
    return (character >= L'0' && character <= L'9') || character == L'.' || character == L'-';
}

bool StringReader::isAllowedInUnquotedString(wchar_t character)
{
    return (character >= L'0' && character <= L'9') || (character >= L'A' && character <= L'Z')
           || (character >= L'a' && character <= L'z') || character == L'_' || character == L'-' || character == L'.'
           || character == L'+';
}

bool StringReader::isQuotedStringStart(wchar_t character)
{
    return character == L'"';
}

bool StringReader::readInt(int* value, CommandError* error)
{
    const int start = m_cursor;
    while (canRead() && isAllowedNumber(peek()))
        skip();
    const std::wstring number = m_string.substr(static_cast<size_t>(start), static_cast<size_t>(m_cursor - start));
    if (number.empty())
    {
        *error = errorHere(kExpectedInteger);
        return false;
    }
    long long result;
    if (!ParseWholeLong(number, INT_MIN, INT_MAX, &result))
    {
        m_cursor = start;
        *error = errorHere(Translate(kInvalidInteger, number));
        return false;
    }
    *value = static_cast<int>(result);
    return true;
}

bool StringReader::readLong(long long* value, CommandError* error)
{
    const int start = m_cursor;
    while (canRead() && isAllowedNumber(peek()))
        skip();
    const std::wstring number = m_string.substr(static_cast<size_t>(start), static_cast<size_t>(m_cursor - start));
    if (number.empty())
    {
        *error = errorHere(kExpectedLong);
        return false;
    }
    if (!ParseWholeLong(number, LLONG_MIN, LLONG_MAX, value))
    {
        m_cursor = start;
        *error = errorHere(Translate(kInvalidLong, number));
        return false;
    }
    return true;
}

bool StringReader::readDouble(double* value, CommandError* error)
{
    const int start = m_cursor;
    while (canRead() && isAllowedNumber(peek()))
        skip();
    const std::wstring number = m_string.substr(static_cast<size_t>(start), static_cast<size_t>(m_cursor - start));
    if (number.empty())
    {
        *error = errorHere(kExpectedDouble);
        return false;
    }
    if (!ParseWholeDouble(number, value))
    {
        m_cursor = start;
        *error = errorHere(Translate(kInvalidDouble, number));
        return false;
    }
    return true;
}

bool StringReader::readFloat(float* value, CommandError* error)
{
    const int start = m_cursor;
    while (canRead() && isAllowedNumber(peek()))
        skip();
    const std::wstring number = m_string.substr(static_cast<size_t>(start), static_cast<size_t>(m_cursor - start));
    if (number.empty())
    {
        *error = errorHere(kExpectedFloat);
        return false;
    }
    double result;
    if (!ParseWholeDouble(number, &result))
    {
        m_cursor = start;
        *error = errorHere(Translate(kInvalidFloat, number));
        return false;
    }
    *value = static_cast<float>(result);
    return true;
}

bool StringReader::readBoolean(bool* value, CommandError* error)
{
    const int start = m_cursor;
    std::wstring text;
    if (!readString(&text, error))
        return false;
    if (text.empty())
    {
        *error = errorHere(kExpectedBoolean);
        return false;
    }
    if (text == L"true")
        *value = true;
    else if (text == L"false")
        *value = false;
    else
    {
        m_cursor = start;
        *error = errorHere(Translate(kInvalidBoolean, text));
        return false;
    }
    return true;
}

std::wstring StringReader::readUnquotedString()
{
    const int start = m_cursor;
    while (canRead() && isAllowedInUnquotedString(peek()))
        skip();
    return m_string.substr(static_cast<size_t>(start), static_cast<size_t>(m_cursor - start));
}

bool StringReader::readQuotedString(std::wstring* value, CommandError* error)
{
    value->clear();
    if (!canRead())
        return true;
    if (!isQuotedStringStart(peek()))
    {
        *error = errorHere(kExpectedStartOfQuote);
        return false;
    }
    const wchar_t terminator = read();
    bool escaped = false;
    while (canRead())
    {
        const wchar_t character = read();
        if (escaped)
        {
            if (character == terminator || character == L'\\')
            {
                *value += character;
                escaped = false;
            }
            else
            {
                setCursor(getCursor() - 1);
                *error = errorHere(Translate(kInvalidEscape, CharacterText(character)));
                return false;
            }
        }
        else if (character == L'\\')
            escaped = true;
        else if (character == terminator)
            return true;
        else
            *value += character;
    }
    *error = errorHere(kExpectedEndOfQuote);
    return false;
}

bool StringReader::readString(std::wstring* value, CommandError* error)
{
    if (canRead() && isQuotedStringStart(peek()))
        return readQuotedString(value, error);
    *value = readUnquotedString();
    return true;
}

bool StringReader::expect(wchar_t character, CommandError* error)
{
    if (!canRead() || peek() != character)
    {
        *error = errorHere(Translate(kExpectedSymbol, CharacterText(character)));
        return false;
    }
    skip();
    return true;
}

bool DoubleRange::matches(double value) const
{
    if (hasMinimum && value < minimum)
        return false;
    if (hasMaximum && value > maximum)
        return false;
    return true;
}

EntitySelector::EntitySelector()
    : maxResults(1),
      includesEntities(false),
      worldLimited(false),
      currentEntity(false),
      usesSelector(false),
      sort(kSortArbitrary),
      hasName(false),
      nameInverted(false),
      hasDistance(false),
      hasLevel(false),
      hasGameMode(false),
      gameModeInverted(false),
      gameMode(0),
      hasType(false),
      typeInverted(false),
      hasX(false),
      hasY(false),
      hasZ(false),
      x(0.0),
      y(0.0),
      z(0.0)
{
    distance.hasMinimum = false;
    distance.hasMaximum = false;
    distance.minimum = 0.0;
    distance.maximum = 0.0;
    level = distance;
}

bool ParseEntitySelector(StringReader& reader, EntitySelector* selector, CommandError* error)
{
    *selector = EntitySelector();
    if (reader.canRead() && reader.peek() == L'@')
    {
        reader.skip();
        selector->usesSelector = true;
        if (!reader.canRead())
        {
            *error = reader.errorHere(kMissingSelectorType);
            return false;
        }
        const int start = reader.getCursor();
        const wchar_t type = reader.read();
        SelectorParseState state = {};
        switch (type)
        {
        case L'p':
            selector->maxResults = 1;
            selector->includesEntities = false;
            selector->sort = EntitySelector::kSortNearest;
            state.typeLimited = true;
            break;
        case L'a':
            selector->maxResults = kMaxResults;
            selector->includesEntities = false;
            selector->sort = EntitySelector::kSortArbitrary;
            state.typeLimited = true;
            break;
        case L'r':
            selector->maxResults = 1;
            selector->includesEntities = false;
            selector->sort = EntitySelector::kSortRandom;
            state.typeLimited = true;
            break;
        case L's':
            selector->maxResults = 1;
            selector->includesEntities = true;
            selector->currentEntity = true;
            break;
        case L'e':
            selector->maxResults = kMaxResults;
            selector->includesEntities = true;
            selector->sort = EntitySelector::kSortArbitrary;
            break;
        default:
            reader.setCursor(start);
            *error = reader.errorHere(Translate(kUnknownSelectorType, L"@" + CharacterText(type)));
            return false;
        }
        if (reader.canRead() && reader.peek() == L'[')
        {
            reader.skip();
            if (!ParseSelectorOptions(reader, selector, &state, error))
                return false;
        }
        return true;
    }

    const int start = reader.getCursor();
    std::wstring name;
    if (!reader.readString(&name, error))
        return false;
    if (name.empty() || name.size() > 16)
    {
        reader.setCursor(start);
        *error = reader.errorHere(kInvalidNameOrUuid);
        return false;
    }
    selector->includesEntities = false;
    selector->playerName = name;
    selector->maxResults = 1;
    return true;
}

bool EntitySelector::findEntities(const CommandSource& source, std::vector<boost::shared_ptr<Entity> >* entities,
                                  CommandError* error) const
{
    entities->clear();
    if (usesSelector && source.permissionLevel < 2)
    {
        *error = MakeError(kSelectorNotAllowed);
        return false;
    }
    if (!includesEntities)
    {
        std::vector<boost::shared_ptr<ServerPlayer> > players;
        if (!findPlayers(source, &players, error))
            return false;
        for (size_t index = 0; index < players.size(); ++index)
            entities->push_back(players[index]);
        return true;
    }
    const Vec3d position = SelectorPosition(*this, source);
    if (currentEntity)
    {
        if (source.player && EntityMatches(*this, source.player, position))
            entities->push_back(source.player);
        return true;
    }
    if (gMinecraftServer == NULL)
        return true;
    ServerLevel* sourceLevel = SourceLevel(source);
    for (unsigned int levelIndex = 0; levelIndex < gMinecraftServer->mLevels.length; ++levelIndex)
    {
        ServerLevel* level = gMinecraftServer->mLevels[levelIndex];
        if (level == NULL || (worldLimited && level != sourceLevel))
            continue;
        const std::vector<boost::shared_ptr<Entity> > all = level->getAllEntities();
        for (size_t index = 0; index < all.size(); ++index)
        {
            const boost::shared_ptr<Entity>& entity = all[index];
            if (entity && entity->isAlive() && EntityMatches(*this, entity, position))
                entities->push_back(entity);
        }
    }
    SortAndLimit(*this, position, entities);
    return true;
}

bool EntitySelector::findPlayers(const CommandSource& source, std::vector<boost::shared_ptr<ServerPlayer> >* players,
                                 CommandError* error) const
{
    players->clear();
    if (usesSelector && source.permissionLevel < 2)
    {
        *error = MakeError(kSelectorNotAllowed);
        return false;
    }
    if (!playerName.empty())
    {
        boost::shared_ptr<ServerPlayer> player = FindOnlinePlayer(playerName);
        if (player)
            players->push_back(player);
        return true;
    }
    const Vec3d position = SelectorPosition(*this, source);
    if (currentEntity)
    {
        if (source.player && EntityMatches(*this, source.player, position))
            players->push_back(source.player);
        return true;
    }
    if (gMinecraftServer == NULL || gMinecraftServer->getPlayers() == NULL)
        return true;
    ServerLevel* sourceLevel = SourceLevel(source);
    std::vector<boost::shared_ptr<ServerPlayer> >* all = gMinecraftServer->getPlayers()->getPlayers();
    for (size_t index = 0; index < all->size(); ++index)
    {
        boost::shared_ptr<ServerPlayer> player = all->at(index);
        if (!player || (worldLimited && player->mLevel != sourceLevel))
            continue;
        if (EntityMatches(*this, player, position))
            players->push_back(player);
    }
    SortAndLimit(*this, position, players);
    return true;
}

Vec3d Coordinates::resolvePosition(const CommandSource& source) const
{
    Vec3d result = source.position;
    if (!local)
    {
        ApplyCoordinate(relative[0], value[0], source.position.x, &result.x);
        ApplyCoordinate(relative[1], value[1], source.position.y, &result.y);
        ApplyCoordinate(relative[2], value[2], source.position.z, &result.z);
        return result;
    }
    const float yaw = source.yRotation;
    const float pitch = source.xRotation;
    const float f0 = std::cos(static_cast<float>((yaw + 90.0f) * kPi / 180.0));
    const float f1 = std::sin(static_cast<float>((yaw + 90.0f) * kPi / 180.0));
    const float f2 = std::cos(static_cast<float>(-pitch * kPi / 180.0));
    const float f3 = std::sin(static_cast<float>(-pitch * kPi / 180.0));
    const float f4 = std::cos(static_cast<float>((-pitch + 90.0f) * kPi / 180.0));
    const float f5 = std::sin(static_cast<float>((-pitch + 90.0f) * kPi / 180.0));
    const Vec3d forward = {static_cast<double>(f0 * f2), static_cast<double>(f3), static_cast<double>(f1 * f2)};
    const Vec3d up = {static_cast<double>(f0 * f4), static_cast<double>(f5), static_cast<double>(f1 * f4)};
    const Vec3d left = {-(forward.y * up.z - forward.z * up.y), -(forward.z * up.x - forward.x * up.z),
                        -(forward.x * up.y - forward.y * up.x)};
    result.x = source.position.x + forward.x * value[2] + up.x * value[1] + left.x * value[0];
    result.y = source.position.y + forward.y * value[2] + up.y * value[1] + left.y * value[0];
    result.z = source.position.z + forward.z * value[2] + up.z * value[1] + left.z * value[0];
    return result;
}

void Coordinates::resolveRotation(const CommandSource& source, float* yRotation, float* xRotation) const
{
    *yRotation = static_cast<float>(relative[0] ? source.yRotation + value[0] : value[0]);
    *xRotation = static_cast<float>(relative[1] ? source.xRotation + value[1] : value[1]);
}

ParsedArgument::ParsedArgument() : integer(0), number(0.0), boolean(false)
{
    coordinates.local = false;
    coordinates.count = 0;
    for (int axis = 0; axis < 3; ++axis)
    {
        coordinates.relative[axis] = false;
        coordinates.value[axis] = 0.0;
    }
}

std::shared_ptr<ArgumentType> IntegerArgument(int minimum, int maximum)
{
    return std::shared_ptr<ArgumentType>(new IntegerArgumentType(minimum, maximum));
}

std::shared_ptr<ArgumentType> BoolArgument()
{
    return std::shared_ptr<ArgumentType>(new BoolArgumentType());
}

std::shared_ptr<ArgumentType> WordArgument()
{
    return std::shared_ptr<ArgumentType>(new WordArgumentType());
}

std::shared_ptr<ArgumentType> GreedyStringArgument()
{
    return std::shared_ptr<ArgumentType>(new GreedyStringArgumentType());
}

std::shared_ptr<ArgumentType> MessageArgument()
{
    return std::shared_ptr<ArgumentType>(new MessageArgumentType());
}

std::shared_ptr<ArgumentType> EntityArgument(bool single, bool playersOnly)
{
    return std::shared_ptr<ArgumentType>(new EntityArgumentType(single, playersOnly));
}

std::shared_ptr<ArgumentType> GameProfileArgument()
{
    return std::shared_ptr<ArgumentType>(new GameProfileArgumentType());
}

std::shared_ptr<ArgumentType> Vec3Argument()
{
    return std::shared_ptr<ArgumentType>(new Vec3ArgumentType(false));
}

std::shared_ptr<ArgumentType> BlockPosArgument()
{
    return std::shared_ptr<ArgumentType>(new Vec3ArgumentType(true));
}

std::shared_ptr<ArgumentType> RotationArgument()
{
    return std::shared_ptr<ArgumentType>(new RotationArgumentType());
}

std::shared_ptr<ArgumentType> TimeArgument()
{
    return std::shared_ptr<ArgumentType>(new TimeArgumentType());
}

std::shared_ptr<ArgumentType> ItemArgument()
{
    return std::shared_ptr<ArgumentType>(new ItemArgumentType());
}

CommandContext::CommandContext(const CommandSource& source, const std::wstring& input)
    : m_source(&source),
      m_input(input)
{
}

const CommandSource& CommandContext::getSource() const
{
    return *m_source;
}

const std::wstring& CommandContext::getInput() const
{
    return m_input;
}

bool CommandContext::hasArgument(const std::wstring& name) const
{
    return m_arguments.find(name) != m_arguments.end();
}

const ParsedArgument& CommandContext::getArgument(const std::wstring& name) const
{
    static const ParsedArgument kEmpty;
    std::map<std::wstring, ParsedArgument>::const_iterator it = m_arguments.find(name);
    return it == m_arguments.end() ? kEmpty : it->second;
}

void CommandContext::setArgument(const std::wstring& name, const ParsedArgument& argument)
{
    m_arguments[name] = argument;
}

std::wstring CommandContext::getMessage(const std::wstring& name) const
{
    const ParsedArgument& argument = getArgument(name);
    if (m_source->permissionLevel < 2 || argument.partSelectors.empty())
        return argument.text;
    std::wstring result;
    int copied = 0;
    for (size_t part = 0; part < argument.partSelectors.size(); ++part)
    {
        result += argument.text.substr(static_cast<size_t>(copied),
                                       static_cast<size_t>(argument.partStarts[part] - copied));
        std::vector<boost::shared_ptr<Entity> > entities;
        CommandError ignored;
        if (argument.partSelectors[part].findEntities(*m_source, &entities, &ignored))
        {
            for (size_t index = 0; index < entities.size(); ++index)
            {
                if (index > 0)
                    result += L", ";
                boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(entities[index]);
                result += player ? player->getName() : entities[index]->getName();
            }
        }
        copied = argument.partEnds[part];
    }
    result += argument.text.substr(static_cast<size_t>(copied));
    return result;
}

bool CommandContext::getEntities(const std::wstring& name, std::vector<boost::shared_ptr<Entity> >* entities,
                                 CommandError* error) const
{
    if (!getArgument(name).selector.findEntities(*m_source, entities, error))
        return false;
    if (entities->empty())
    {
        *error = MakeError(kNoEntityFound);
        return false;
    }
    return true;
}

bool CommandContext::getEntity(const std::wstring& name, boost::shared_ptr<Entity>* entity, CommandError* error) const
{
    std::vector<boost::shared_ptr<Entity> > entities;
    if (!getEntities(name, &entities, error))
        return false;
    if (entities.size() > 1)
    {
        *error = MakeError(kTooManyEntities);
        return false;
    }
    *entity = entities[0];
    return true;
}

bool CommandContext::getPlayers(const std::wstring& name, std::vector<boost::shared_ptr<ServerPlayer> >* players,
                                CommandError* error) const
{
    if (!getArgument(name).selector.findPlayers(*m_source, players, error))
        return false;
    if (players->empty())
    {
        *error = MakeError(kNoPlayerFound);
        return false;
    }
    return true;
}

bool CommandContext::getPlayer(const std::wstring& name, boost::shared_ptr<ServerPlayer>* player,
                               CommandError* error) const
{
    std::vector<boost::shared_ptr<ServerPlayer> > players;
    if (!getPlayers(name, &players, error))
        return false;
    if (players.size() > 1)
    {
        *error = MakeError(kTooManyPlayers);
        return false;
    }
    *player = players[0];
    return true;
}

CommandNode::CommandNode(Kind kind, const std::wstring& name, std::shared_ptr<ArgumentType> type)
    : m_kind(kind),
      m_name(name),
      m_type(type),
      m_redirect(NULL)
{
}

CommandNode* CommandNode::then(CommandNode* child)
{
    if (child->m_kind == kArgument)
        m_argumentsInOrder.push_back(child);
    std::unique_ptr<CommandNode> owned(child);
    std::vector<std::unique_ptr<CommandNode> >::iterator position = m_children.begin();
    while (position != m_children.end())
    {
        const bool childLiteral = child->m_kind == kLiteral;
        const bool otherLiteral = (*position)->m_kind == kLiteral;
        if (childLiteral != otherLiteral ? childLiteral : child->m_name < (*position)->m_name)
            break;
        ++position;
    }
    m_children.insert(position, std::move(owned));
    return this;
}

CommandNode* CommandNode::executes(CommandFunction command)
{
    m_command = command;
    return this;
}

CommandNode* CommandNode::requires(Requirement requirement)
{
    m_requirement = requirement;
    return this;
}

CommandNode* CommandNode::redirect(CommandNode* target)
{
    m_redirect = target;
    return this;
}

CommandNode::Kind CommandNode::getKind() const
{
    return m_kind;
}

const std::wstring& CommandNode::getName() const
{
    return m_name;
}

std::wstring CommandNode::getUsageText() const
{
    return m_kind == kArgument ? L"<" + m_name + L">" : m_name;
}

bool CommandNode::canUse(const CommandSource& source) const
{
    return !m_requirement || m_requirement(source);
}

const CommandFunction& CommandNode::getCommand() const
{
    return m_command;
}

CommandNode* CommandNode::getRedirect() const
{
    return m_redirect;
}

const std::vector<std::unique_ptr<CommandNode> >& CommandNode::getChildren() const
{
    return m_children;
}

const ArgumentType* CommandNode::getType() const
{
    return m_type.get();
}

CommandNode* CommandNode::findLiteral(const std::wstring& name) const
{
    for (size_t index = 0; index < m_children.size(); ++index)
        if (m_children[index]->m_kind == kLiteral && m_children[index]->m_name == name)
            return m_children[index].get();
    return NULL;
}

const std::vector<CommandNode*>& CommandNode::getArgumentsInOrder() const
{
    return m_argumentsInOrder;
}

CommandNode* Literal(const std::wstring& name)
{
    return new CommandNode(CommandNode::kLiteral, name, std::shared_ptr<ArgumentType>());
}

CommandNode* Argument(const std::wstring& name, std::shared_ptr<ArgumentType> type)
{
    return new CommandNode(CommandNode::kArgument, name, type);
}

CommandDispatcher::CommandDispatcher() : m_root(CommandNode::kRoot, L"", std::shared_ptr<ArgumentType>())
{
}

CommandNode* CommandDispatcher::registerCommand(CommandNode* literal)
{
    m_root.then(literal);
    return literal;
}

CommandNode* CommandDispatcher::getRoot()
{
    return &m_root;
}

ParseResults CommandDispatcher::parse(const std::wstring& input, const CommandSource& source)
{
    StringReader reader(input);
    if (reader.canRead() && reader.peek() == L'/')
        reader.skip();
    ParseResults context;
    context.input = input;
    context.cursor = reader.getCursor();
    return parseNodes(&m_root, reader, context, source);
}

ParseResults CommandDispatcher::parseNodes(CommandNode* node, const StringReader& originalReader,
                                           const ParseResults& contextSoFar, const CommandSource& source)
{
    std::vector<CommandError> errors;
    std::vector<ParseResults> potentials;

    std::vector<CommandNode*> relevant;
    {
        StringReader probe = originalReader;
        const int start = probe.getCursor();
        while (probe.canRead() && probe.peek() != L' ')
            probe.skip();
        const std::wstring text = probe.getString().substr(static_cast<size_t>(start),
                                                           static_cast<size_t>(probe.getCursor() - start));
        CommandNode* literal = node->findLiteral(text);
        if (literal != NULL)
            relevant.push_back(literal);
        else
            relevant = node->getArgumentsInOrder();
    }

    for (size_t index = 0; index < relevant.size(); ++index)
    {
        CommandNode* child = relevant[index];
        if (!child->canUse(source))
            continue;
        ParseResults context = contextSoFar;
        StringReader reader = originalReader;
        CommandError error;
        bool parsed;
        if (child->getKind() == CommandNode::kLiteral)
        {
            const int start = reader.getCursor();
            const std::wstring& literal = child->getName();
            parsed = false;
            if (reader.canRead(static_cast<int>(literal.size()))
                && reader.getString().compare(static_cast<size_t>(start), literal.size(), literal) == 0)
            {
                reader.setCursor(start + static_cast<int>(literal.size()));
                if (!reader.canRead() || reader.peek() == L' ')
                    parsed = true;
                else
                    reader.setCursor(start);
            }
            if (!parsed)
                error = reader.errorHere(Translate(kLiteralIncorrect, literal));
        }
        else
        {
            ParsedArgument argument;
            parsed = child->getType()->parse(reader, &argument, &error);
            if (parsed)
                context.arguments[child->getName()] = argument;
        }
        if (parsed && reader.canRead() && reader.peek() != L' ')
        {
            error = reader.errorHere(kExpectedSeparator);
            parsed = false;
        }
        if (!parsed)
        {
            errors.push_back(error);
            continue;
        }
        context.nodes.push_back(child);
        context.command = child->getCommand();
        context.cursor = reader.getCursor();
        if (reader.canRead(child->getRedirect() == NULL ? 2 : 1))
        {
            reader.skip();
            if (child->getRedirect() != NULL)
                return parseNodes(child->getRedirect(), reader, context, source);
            potentials.push_back(parseNodes(child, reader, context, source));
        }
        else
        {
            context.exceptions.clear();
            potentials.push_back(context);
        }
    }

    if (!potentials.empty())
    {
        std::stable_sort(potentials.begin(), potentials.end(),
                         [](const ParseResults& first, const ParseResults& second) {
                             const bool firstCanRead = first.cursor < static_cast<int>(first.input.size());
                             const bool secondCanRead = second.cursor < static_cast<int>(second.input.size());
                             if (firstCanRead != secondCanRead)
                                 return !firstCanRead;
                             if (first.exceptions.empty() != second.exceptions.empty())
                                 return first.exceptions.empty();
                             return false;
                         });
        return potentials[0];
    }

    ParseResults result = contextSoFar;
    result.cursor = originalReader.getCursor();
    result.exceptions = errors;
    return result;
}

bool CommandDispatcher::execute(const ParseResults& parse, const CommandSource& source, CommandError* error)
{
    StringReader reader(parse.input);
    reader.setCursor(parse.cursor);
    if (reader.canRead())
    {
        if (parse.exceptions.size() == 1)
            *error = parse.exceptions[0];
        else if (parse.nodes.empty())
            *error = reader.errorHere(kUnknownCommand);
        else
            *error = reader.errorHere(kUnknownArgument);
        return false;
    }
    if (!parse.command)
    {
        *error = reader.errorHere(kUnknownCommand);
        return false;
    }
    CommandContext context(source, parse.input);
    for (std::map<std::wstring, ParsedArgument>::const_iterator it = parse.arguments.begin();
         it != parse.arguments.end(); ++it)
        context.setArgument(it->first, it->second);
    return parse.command(context, error);
}

std::vector<std::pair<CommandNode*, std::wstring> > CommandDispatcher::getSmartUsage(CommandNode* node,
                                                                                     const CommandSource& source)
{
    std::vector<std::pair<CommandNode*, std::wstring> > result;
    const bool optional = static_cast<bool>(node->getCommand());
    const std::vector<std::unique_ptr<CommandNode> >& children = node->getChildren();
    for (size_t index = 0; index < children.size(); ++index)
    {
        std::wstring usage;
        if (getSmartUsage(children[index].get(), source, optional, false, &usage))
            result.push_back(std::make_pair(children[index].get(), usage));
    }
    return result;
}

bool CommandDispatcher::getSmartUsage(CommandNode* node, const CommandSource& source, bool optional, bool deep,
                                      std::wstring* usage)
{
    if (!node->canUse(source))
        return false;
    const std::wstring self = optional ? L"[" + node->getUsageText() + L"]" : node->getUsageText();
    const bool childOptional = static_cast<bool>(node->getCommand());
    const std::wstring open = childOptional ? L"[" : L"(";
    const std::wstring close = childOptional ? L"]" : L")";

    if (!deep)
    {
        if (node->getRedirect() != NULL)
        {
            const std::wstring redirect = node->getRedirect() == &m_root ? L"..."
                                                                         : L"-> " + node->getRedirect()->getUsageText();
            *usage = self + L" " + redirect;
            return true;
        }
        std::vector<CommandNode*> children;
        for (size_t index = 0; index < node->getChildren().size(); ++index)
            if (node->getChildren()[index]->canUse(source))
                children.push_back(node->getChildren()[index].get());
        if (children.size() == 1)
        {
            std::wstring childUsage;
            if (getSmartUsage(children[0], source, childOptional, childOptional, &childUsage))
            {
                *usage = self + L" " + childUsage;
                return true;
            }
        }
        else if (children.size() > 1)
        {
            std::vector<std::wstring> childUsages;
            for (size_t index = 0; index < children.size(); ++index)
            {
                std::wstring childUsage;
                if (getSmartUsage(children[index], source, childOptional, true, &childUsage)
                    && std::find(childUsages.begin(), childUsages.end(), childUsage) == childUsages.end())
                    childUsages.push_back(childUsage);
            }
            if (childUsages.size() == 1)
            {
                *usage = self + L" " + (childOptional ? L"[" + childUsages[0] + L"]" : childUsages[0]);
                return true;
            }
            if (childUsages.size() > 1)
            {
                std::wstring builder = open;
                for (size_t index = 0; index < children.size(); ++index)
                {
                    if (index > 0)
                        builder += L"|";
                    builder += children[index]->getUsageText();
                }
                *usage = self + L" " + builder + close;
                return true;
            }
        }
    }
    *usage = self;
    return true;
}

}
