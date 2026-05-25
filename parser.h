#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>

struct Player {
    std::string name;
    int lives = 4;
    bool isComputer = false;
};

bool loadConfig(const std::string& fileName, std::vector<Player>& players, int& gameCount, std::string& error);

#endif
