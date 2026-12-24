#ifndef PLATFORM_PC_PCCOMMANDPARSER_HPP
#define PLATFORM_PC_PCCOMMANDPARSER_HPP

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>

class Entity;
class ServerPlayer;

namespace PcCommand
{

struct Vec3d
{
    double x;
    double y;
    double z;
};

struct CommandSource
{
    boost::shared_ptr<ServerPlayer> player;
    std::wstring name;
    int permissionLevel;
    bool console;
    Vec3d position;
    float yRotation;
    float xRotation;
    int dimension;
};

struct CommandError
{
    std::wstring message;
    bool hasContext;
    std::wstring input;
    int cursor;
};

CommandError MakeError(const std::wstring& message);

std::wstring Translate(const std::wstring& pattern, const std::vector<std::wstring>& arguments);
std::wstring Translate(const std::wstring& pattern);
std::wstring Translate(const std::wstring& pattern, const std::wstring& first);
std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second);
std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second,
                       const std::wstring& third);
std::wstring Translate(const std::wstring& pattern, const std::wstring& first, const std::wstring& second,
                       const std::wstring& third, const std::wstring& fourth);

std::wstring WidenAscii(const std::string& text);
std::string NarrowUtf8(const std::wstring& text);
std::wstring WidenUtf8(const std::string& text);
std::wstring IntegerText(long long value);
std::wstring JavaDoubleText(double value);

class StringReader
{
public:
    explicit StringReader(const std::wstring& text);

    const std::wstring& getString() const;
    int getCursor() const;
    void setCursor(int cursor);
    int getTotalLength() const;
    bool canRead(int length = 1) const;
    wchar_t peek(int offset = 0) const;
    wchar_t read();
    void skip();
    void skipWhitespace();
    std::wstring getRemaining() const;

    bool readInt(int* value, CommandError* error);
    bool readLong(long long* value, CommandError* error);
    bool readDouble(double* value, CommandError* error);
    bool readFloat(float* value, CommandError* error);
    bool readBoolean(bool* value, CommandError* error);
    std::wstring readUnquotedString();
    bool readQuotedString(std::wstring* value, CommandError* error);
    bool readString(std::wstring* value, CommandError* error);
    bool expect(wchar_t character, CommandError* error);

    CommandError errorHere(const std::wstring& message) const;

    static bool isAllowedNumber(wchar_t character);
    static bool isAllowedInUnquotedString(wchar_t character);
    static bool isQuotedStringStart(wchar_t character);

private:
    std::wstring m_string;
    int m_cursor;
};

struct DoubleRange
{
    bool hasMinimum;
    bool hasMaximum;
    double minimum;
    double maximum;
    bool matches(double value) const;
};

class EntitySelector
{
public:
    enum Sort
    {
        kSortArbitrary,
        kSortNearest,
        kSortFurthest,
        kSortRandom
    };

    EntitySelector();

    bool findEntities(const CommandSource& source, std::vector<boost::shared_ptr<Entity> >* entities,
                      CommandError* error) const;
    bool findPlayers(const CommandSource& source, std::vector<boost::shared_ptr<ServerPlayer> >* players,
                     CommandError* error) const;

    int maxResults;
    bool includesEntities;
    bool worldLimited;
    bool currentEntity;
    bool usesSelector;
    std::wstring playerName;
    Sort sort;
    bool hasName;
    bool nameInverted;
    std::wstring name;
    bool hasDistance;
    DoubleRange distance;
    bool hasLevel;
    DoubleRange level;
    bool hasGameMode;
    bool gameModeInverted;
    int gameMode;
    bool hasType;
    bool typeInverted;
    std::wstring type;
    bool hasX;
    bool hasY;
    bool hasZ;
    double x;
    double y;
    double z;
};

bool ParseEntitySelector(StringReader& reader, EntitySelector* selector, CommandError* error);

struct Coordinates
{
    bool local;
    bool relative[3];
    double value[3];
    int count;

    Vec3d resolvePosition(const CommandSource& source) const;
    void resolveRotation(const CommandSource& source, float* yRotation, float* xRotation) const;
};

struct ParsedArgument
{
    ParsedArgument();

    int integer;
    double number;
    bool boolean;
    std::wstring text;
    EntitySelector selector;
    Coordinates coordinates;
    std::vector<int> partStarts;
    std::vector<int> partEnds;
    std::vector<EntitySelector> partSelectors;
};

class ArgumentType
{
public:
    virtual ~ArgumentType() {}
    virtual bool parse(StringReader& reader, ParsedArgument* result, CommandError* error) const = 0;
};

std::shared_ptr<ArgumentType> IntegerArgument(int minimum, int maximum);
std::shared_ptr<ArgumentType> BoolArgument();
std::shared_ptr<ArgumentType> WordArgument();
std::shared_ptr<ArgumentType> GreedyStringArgument();
std::shared_ptr<ArgumentType> MessageArgument();
std::shared_ptr<ArgumentType> EntityArgument(bool single, bool playersOnly);
std::shared_ptr<ArgumentType> GameProfileArgument();
std::shared_ptr<ArgumentType> Vec3Argument();
std::shared_ptr<ArgumentType> BlockPosArgument();
std::shared_ptr<ArgumentType> RotationArgument();
std::shared_ptr<ArgumentType> TimeArgument();
std::shared_ptr<ArgumentType> ItemArgument();

class CommandNode;

class CommandContext
{
public:
    CommandContext(const CommandSource& source, const std::wstring& input);

    const CommandSource& getSource() const;
    const std::wstring& getInput() const;
    bool hasArgument(const std::wstring& name) const;
    const ParsedArgument& getArgument(const std::wstring& name) const;

    std::wstring getMessage(const std::wstring& name) const;
    bool getEntities(const std::wstring& name, std::vector<boost::shared_ptr<Entity> >* entities,
                     CommandError* error) const;
    bool getEntity(const std::wstring& name, boost::shared_ptr<Entity>* entity, CommandError* error) const;
    bool getPlayers(const std::wstring& name, std::vector<boost::shared_ptr<ServerPlayer> >* players,
                    CommandError* error) const;
    bool getPlayer(const std::wstring& name, boost::shared_ptr<ServerPlayer>* player, CommandError* error) const;

    void setArgument(const std::wstring& name, const ParsedArgument& argument);

private:
    const CommandSource* m_source;
    std::wstring m_input;
    std::map<std::wstring, ParsedArgument> m_arguments;
};

typedef std::function<bool(CommandContext& context, CommandError* error)> CommandFunction;
typedef std::function<bool(const CommandSource& source)> Requirement;

class CommandNode
{
public:
    enum Kind
    {
        kRoot,
        kLiteral,
        kArgument
    };

    CommandNode(Kind kind, const std::wstring& name, std::shared_ptr<ArgumentType> type);

    CommandNode* then(CommandNode* child);
    CommandNode* executes(CommandFunction command);
    CommandNode* requires(Requirement requirement);
    CommandNode* redirect(CommandNode* target);

    Kind getKind() const;
    const std::wstring& getName() const;
    std::wstring getUsageText() const;
    bool canUse(const CommandSource& source) const;
    const CommandFunction& getCommand() const;
    CommandNode* getRedirect() const;
    const std::vector<std::unique_ptr<CommandNode> >& getChildren() const;
    const ArgumentType* getType() const;
    CommandNode* findLiteral(const std::wstring& name) const;
    const std::vector<CommandNode*>& getArgumentsInOrder() const;

private:
    Kind m_kind;
    std::wstring m_name;
    std::shared_ptr<ArgumentType> m_type;
    CommandFunction m_command;
    Requirement m_requirement;
    CommandNode* m_redirect;
    std::vector<std::unique_ptr<CommandNode> > m_children;
    std::vector<CommandNode*> m_argumentsInOrder;
};

CommandNode* Literal(const std::wstring& name);
CommandNode* Argument(const std::wstring& name, std::shared_ptr<ArgumentType> type);

struct ParseResults
{
    std::vector<CommandNode*> nodes;
    std::map<std::wstring, ParsedArgument> arguments;
    CommandFunction command;
    std::wstring input;
    int cursor;
    std::vector<CommandError> exceptions;
};

class CommandDispatcher
{
public:
    CommandDispatcher();

    CommandNode* registerCommand(CommandNode* literal);
    CommandNode* getRoot();

    ParseResults parse(const std::wstring& input, const CommandSource& source);
    bool execute(const ParseResults& parse, const CommandSource& source, CommandError* error);
    std::vector<std::pair<CommandNode*, std::wstring> > getSmartUsage(CommandNode* node, const CommandSource& source);

private:
    ParseResults parseNodes(CommandNode* node, const StringReader& originalReader, const ParseResults& context,
                            const CommandSource& source);
    bool getSmartUsage(CommandNode* node, const CommandSource& source, bool optional, bool deep, std::wstring* usage);

    CommandNode m_root;
};

}

#endif
