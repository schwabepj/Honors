#include "parser.h"

#include <cctype>
#include <fstream>
#include <sstream>

struct ConfigParser {
    std::string text;
    std::size_t position = 0;
    std::string error;

    ConfigParser(const std::string& configText) : text(configText) {}

    void skipWhitespace()
    {
        while (position < text.size() && std::isspace(static_cast<unsigned char>(text[position])))
        {
            position++;
        }
    }

    bool consume(char expected)
    {
        skipWhitespace();
        if (position < text.size() && text[position] == expected)
        {
            position++;
            return true;
        }

        error = std::string("Expected '") + expected + "'.";
        return false;
    }

    bool parseString(std::string& value)
    {
        skipWhitespace();
        if (position >= text.size() || text[position] != '"')
        {
            error = "Expected a string.";
            return false;
        }

        position++;
        value = "";

        while (position < text.size())
        {
            const char current = text[position++];
            if (current == '"')
            {
                return true;
            }

            if (current == '\\')
            {
                if (position >= text.size())
                {
                    error = "Unfinished escape sequence in string.";
                    return false;
                }

                const char escaped = text[position++];
                if (escaped == '"' || escaped == '\\' || escaped == '/')
                {
                    value += escaped;
                }
                else if (escaped == 'n')
                {
                    value += '\n';
                }
                else if (escaped == 't')
                {
                    value += '\t';
                }
                else
                {
                    error = "Unsupported escape sequence in string.";
                    return false;
                }
            }
            else
            {
                value += current;
            }
        }

        error = "Unfinished string.";
        return false;
    }

    bool parseBool(bool& value)
    {
        skipWhitespace();
        if (text.compare(position, 4, "true") == 0)
        {
            position += 4;
            value = true;
            return true;
        }

        if (text.compare(position, 5, "false") == 0)
        {
            position += 5;
            value = false;
            return true;
        }

        error = "Expected true or false.";
        return false;
    }

    bool parseInt(int& value)
    {
        skipWhitespace();
        if (position >= text.size() || !std::isdigit(static_cast<unsigned char>(text[position])))
        {
            error = "Expected a positive whole number.";
            return false;
        }

        int parsedValue = 0;
        while (position < text.size() && std::isdigit(static_cast<unsigned char>(text[position])))
        {
            parsedValue = parsedValue * 10 + (text[position] - '0');
            position++;
        }

        value = parsedValue;
        return true;
    }

    bool skipValue()
    {
        skipWhitespace();
        if (position >= text.size())
        {
            error = "Expected a value.";
            return false;
        }

        if (text[position] == '"')
        {
            std::string ignored;
            return parseString(ignored);
        }

        if (text[position] == '{')
        {
            position++;
            skipWhitespace();
            if (position < text.size() && text[position] == '}')
            {
                position++;
                return true;
            }

            while (true)
            {
                std::string key;
                if (!parseString(key) || !consume(':') || !skipValue())
                {
                    return false;
                }

                skipWhitespace();
                if (position < text.size() && text[position] == '}')
                {
                    position++;
                    return true;
                }

                if (!consume(','))
                {
                    return false;
                }
            }
        }

        if (text[position] == '[')
        {
            position++;
            skipWhitespace();
            if (position < text.size() && text[position] == ']')
            {
                position++;
                return true;
            }

            while (true)
            {
                if (!skipValue())
                {
                    return false;
                }

                skipWhitespace();
                if (position < text.size() && text[position] == ']')
                {
                    position++;
                    return true;
                }

                if (!consume(','))
                {
                    return false;
                }
            }
        }

        if (text.compare(position, 4, "true") == 0)
        {
            position += 4;
            return true;
        }

        if (text.compare(position, 5, "false") == 0)
        {
            position += 5;
            return true;
        }

        if (text.compare(position, 4, "null") == 0)
        {
            position += 4;
            return true;
        }

        if (text[position] == '-' || std::isdigit(static_cast<unsigned char>(text[position])))
        {
            position++;
            while (position < text.size() &&
                   (std::isdigit(static_cast<unsigned char>(text[position])) ||
                    text[position] == '.' ||
                    text[position] == 'e' ||
                    text[position] == 'E' ||
                    text[position] == '+' ||
                    text[position] == '-'))
            {
                position++;
            }
            return true;
        }

        error = "Unsupported value in JSON.";
        return false;
    }

    bool parsePlayer(Player& player, int playerNumber)
    {
        if (!consume('{'))
        {
            return false;
        }

        player.name = "Player " + std::to_string(playerNumber);
        bool hasComputerSetting = false;

        skipWhitespace();
        if (position < text.size() && text[position] == '}')
        {
            position++;
            error = "Each player must include isComputer.";
            return false;
        }

        while (true)
        {
            std::string key;
            if (!parseString(key) || !consume(':'))
            {
                return false;
            }

            if (key == "name")
            {
                if (!parseString(player.name))
                {
                    return false;
                }
            }
            else if (key == "isComputer" || key == "computer")
            {
                if (!parseBool(player.isComputer))
                {
                    return false;
                }
                hasComputerSetting = true;
            }
            else if (!skipValue())
            {
                return false;
            }

            skipWhitespace();
            if (position < text.size() && text[position] == '}')
            {
                position++;
                break;
            }

            if (!consume(','))
            {
                return false;
            }
        }

        if (!hasComputerSetting)
        {
            error = "Each player must include isComputer.";
            return false;
        }

        return true;
    }

    bool parsePlayers(std::vector<Player>& players)
    {
        if (!consume('['))
        {
            return false;
        }

        skipWhitespace();
        if (position < text.size() && text[position] == ']')
        {
            error = "Config must include at least 2 players.";
            return false;
        }

        while (true)
        {
            Player player;
            if (!parsePlayer(player, static_cast<int>(players.size()) + 1))
            {
                return false;
            }
            players.push_back(player);

            skipWhitespace();
            if (position < text.size() && text[position] == ']')
            {
                position++;
                return true;
            }

            if (!consume(','))
            {
                return false;
            }
        }
    }

    bool parseConfig(std::vector<Player>& players, int& gameCount)
    {
        if (!consume('{'))
        {
            return false;
        }

        bool foundPlayers = false;
        bool foundGameCount = false;

        skipWhitespace();
        if (position < text.size() && text[position] == '}')
        {
            error = "Config must include a players array.";
            return false;
        }

        while (true)
        {
            std::string key;
            if (!parseString(key) || !consume(':'))
            {
                return false;
            }

            if (key == "players")
            {
                if (foundPlayers)
                {
                    error = "Config can only include one players array.";
                    return false;
                }

                if (!parsePlayers(players))
                {
                    return false;
                }
                foundPlayers = true;
            }
            else if (key == "gameCount")
            {
                if (foundGameCount)
                {
                    error = "Config can only include one gameCount value.";
                    return false;
                }

                if (!parseInt(gameCount))
                {
                    return false;
                }
                foundGameCount = true;
            }
            else if (!skipValue())
            {
                return false;
            }

            skipWhitespace();
            if (position < text.size() && text[position] == '}')
            {
                position++;
                break;
            }

            if (!consume(','))
            {
                return false;
            }
        }

        skipWhitespace();
        if (position != text.size())
        {
            error = "Unexpected text after config object.";
            return false;
        }

        if (!foundPlayers)
        {
            error = "Config must include a players array.";
            return false;
        }

        if (!foundGameCount)
        {
            error = "Config must include gameCount.";
            return false;
        }

        if (players.size() < 2 || players.size() > 10)
        {
            error = "Config must include between 2 and 10 players.";
            return false;
        }

        if (gameCount < 1 || gameCount > 10000)
        {
            error = "Config gameCount must be between 1 and 10000.";
            return false;
        }

        return true;
    }
};

bool loadConfig(const std::string& fileName, std::vector<Player>& players, int& gameCount, std::string& error)
{
    std::ifstream configFile(fileName);
    if (!configFile)
    {
        error = "Could not open " + fileName + ".";
        return false;
    }

    std::ostringstream buffer;
    buffer << configFile.rdbuf();

    ConfigParser parser(buffer.str());
    if (!parser.parseConfig(players, gameCount))
    {
        error = parser.error;
        return false;
    }

    return true;
}
