#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "parser.h"

struct Card {
    int rank;
    std::string rankName;
    std::string suit;
};

std::string cardToString(const Card& card)
{
    return card.rankName + " of " + card.suit;
}

bool isKing(const Card& card)
{
    return card.rankName == "King";
}

bool isHighestVisibleCard(const std::vector<Card>& dealtCards, int cardIndex)
{
    return std::none_of(
        dealtCards.begin(),
        dealtCards.end(),
        [&](const Card& card) {
            return card.rank > dealtCards[cardIndex].rank;
        }
    );
}

std::vector<Card> makeDeck()
{
    const std::vector<std::string> suits = {"Hearts", "Diamonds", "Clubs", "Spades"};
    const std::vector<std::string> rankNames = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10",
        "Jack", "Queen", "King", "Ace"
    };

    // all normal card values expect kings are valued the lowest
    const std::vector<int> ranks = {
        2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 1, 14
    };

    std::vector<Card> deck;
    for (const std::string& suit : suits)
    {
        for (int i = 0; i < static_cast<int>(rankNames.size()); ++i)
        {
            deck.push_back({ranks[i], rankNames[i], suit});
        }
    }

    return deck;
}

void clearBadInput()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

////////////////////////////////////////////////////////
//
//  @brief prompts the user for y or n when asked if 
//  they should swap cards
// 
////////////////////////////////////////////////////////
bool getYesOrNo(const std::string& prompt)
{
    std::string answer;

    while (true)
    {
        std::cout << prompt;
        if (std::cin >> answer)
        {
            clearBadInput();

            // make all the characters in the input lowercase just in case
            std::transform(answer.begin(), answer.end(), answer.begin(), [](unsigned char c) 
            {
                return std::tolower(c);
            });

            if (answer == "y" || answer == "yes")
            {
                return true;
            }
            if (answer == "n" || answer == "no")
            {
                return false;
            }
        }
        else
        {
            clearBadInput();
        }

        std::cout << "Please enter y or yes or n or no.\n";
    }
}

int main()
{
    std::random_device randomDevice;
    std::mt19937 rng(randomDevice());

    std::cout << "Highest Card Loses\n";
    std::cout << "Each round, every player gets one card. The highest card loses the round.\n";
    std::cout << "Each player starts with 4 lives.\n";
    std::cout << "Before each round is scored, players act in order.\n";
    std::cout << "Each player may swap cards with the next player, and the last player may draw a new card.\n";
    std::cout << "Computer players swap or draw when they hold the highest visible card.\n";
    std::cout << "Kings are revealed after all cards are dealt and can not be swapped.\n";
    std::cout << "Aces are high. If you lose with an Ace, you lose 2 lives.\n";
    std::cout << "If multiple players tie for the highest card, they all lose lives.\n\n";

    std::vector<Player> players;
    int gameCount = 0;
    std::string configError;
    if (!loadConfig("config.json", players, gameCount, configError))
    {
        std::cout << "Error loading config.json: " << configError << "\n";
        return 1;
    }

    std::cout << "Loaded players from config.json:\n";
    for (const Player& player : players)
    {
        std::cout << player.name << " (" << (player.isComputer ? "computer" : "human") << ")\n";
    }

    std::cout << "Games: " << gameCount << "\n";
    std::cout << "\n";

    int fullLifeWinCount = 0;
    int noWinnerCount = 0;
    std::vector<int> winCounts(players.size(), 0);

    // number of games loop
    for (int game = 1; game <= gameCount; ++game)
    {
        for (Player& player : players)
        {
            player.lives = 4;
        }

        std::cout << "\nGame " << game << " of " << gameCount << "\n";
        std::cout << "====================\n";

        // shuffle the deck
        std::vector<Card> deck = makeDeck();
        std::shuffle(deck.begin(), deck.end(), rng);

        // individual game loop 
        int round = 0;
        int startingPlayerIndex = 0;
        while (true)
        {
            round++;

            const int activePlayerCount = std::count_if(
                players.begin(),
                players.end(),
                [](const Player& player) {
                    return player.lives > 0;
                }
            );

            // if there is only one player left break the loop since the game is over
            if (activePlayerCount <= 1)
            {
                break;
            }

            // check to see if we have enough cards to deal out plus one to give the last player in a round a chance to swap
            if (deck.size() < static_cast<std::size_t>(activePlayerCount + 1))
            {
                deck = makeDeck();
                std::shuffle(deck.begin(), deck.end(), rng);
                std::cout << "\nThe deck was reshuffled.\n";
            }

            std::cout << "\nRound " << round << "\n";
            std::cout << "--------------------\n";

            std::vector<Card> dealtCards;
            std::vector<int> activePlayerIndexes;

            for (int offset = 0; offset < static_cast<int>(players.size()); ++offset)
            {
                const int playerIndex = (startingPlayerIndex + offset) % static_cast<int>(players.size());

                // if a player has no honors left, skip over them
                if (players[playerIndex].lives <= 0)
                {
                    continue;
                }

                Card card = deck.back();
                deck.pop_back();
                dealtCards.push_back(card);
                activePlayerIndexes.push_back(playerIndex);

                std::cout << players[playerIndex].name << " was dealt a card.\n";
            }

            // Check to see if any players got a king
            std::cout << "\nKing reveal\n";
            bool revealedKing = false;
            for (int i = 0; i < static_cast<int>(dealtCards.size()); ++i)
            {
                if (isKing(dealtCards[i]))
                {
                    const int playerIndex = activePlayerIndexes[i];
                    std::cout << players[playerIndex].name << " revealed "
                              << cardToString(dealtCards[i]) << ".\n";
                    revealedKing = true;
                }
            }

            if (!revealedKing)
            {
                std::cout << "No Kings were dealt.\n";
            }

            std::cout << "\nSwap phase\n";
            for (int i = 0; i < static_cast<int>(activePlayerIndexes.size()); ++i)
            {
                const int playerIndex = activePlayerIndexes[i];

                // If there is a player after current player check if player wants to swap cards
                if (i + 1 < static_cast<int>(activePlayerIndexes.size()))
                {
                    const int nextPlayerIndex = activePlayerIndexes[i + 1];
                    std::cout << players[playerIndex].name << " has " << cardToString(dealtCards[i]) << ".\n";
                    std::cout << players[nextPlayerIndex].name << " has "
                              << cardToString(dealtCards[i + 1]) << ".\n";

                    if (isKing(dealtCards[i]))
                    {
                        std::cout << players[playerIndex].name << " has a King, so that card can not be swapped.\n";
                    }
                    else if (isKing(dealtCards[i + 1]))
                    {
                        std::cout << players[nextPlayerIndex].name << " has a King, so that card can not be swapped.\n";
                    }
                    else
                    {
                        bool shouldSwap = false;

                        if (players[playerIndex].isComputer)
                        {
                            shouldSwap = isHighestVisibleCard(dealtCards, i) && dealtCards[i + 1].rank < dealtCards[i].rank;
                            std::cout << players[playerIndex].name
                                      << (shouldSwap ? " chooses to swap.\n" : " chooses not to swap.\n");
                        }
                        else
                        {
                            shouldSwap = getYesOrNo(players[playerIndex].name + ", swap with " + players[nextPlayerIndex].name + "? (y/n): ");
                        }

                        if (shouldSwap)
                        {
                            std::swap(dealtCards[i], dealtCards[i + 1]);
                            std::cout << players[playerIndex].name << " swapped with "
                                      << players[nextPlayerIndex].name << ".\n";
                        }
                    }
                }
                else 
                {
                    // logic for the last player in the round to see if want to draw from the deck
                    bool shouldDraw = false;

                    if (players[playerIndex].isComputer)
                    {
                        shouldDraw = isHighestVisibleCard(dealtCards, i);
                        std::cout << players[playerIndex].name
                                  << (shouldDraw ? " chooses to draw.\n" : " chooses not to draw.\n");
                    }
                    else
                    {
                        shouldDraw = getYesOrNo(players[playerIndex].name + ", draw a new card? (y/n): ");
                    }
                    
                    // if choosing to draw then take a new card from the deck
                    if (shouldDraw)
                    {
                        Card oldCard = dealtCards[i];
                        dealtCards[i] = deck.back();
                        deck.pop_back();

                        std::cout << players[playerIndex].name << " discarded " << cardToString(oldCard)
                                  << " and drew " << cardToString(dealtCards[i]) << ".\n";
                    }
                }
            }

            std::cout << "\nFinal cards\n";
            int highestRank = 0;
            for (int i = 0; i < static_cast<int>(dealtCards.size()); ++i)
            {
                highestRank = std::max(highestRank, dealtCards[i].rank);
                std::cout << players[activePlayerIndexes[i]].name << " has "
                          << cardToString(dealtCards[i]) << ".\n";
            }

            std::cout << "Loser";
            int loserCount = 0;

            for (int i = 0; i < static_cast<int>(dealtCards.size()); ++i)
            {
                if (dealtCards[i].rank == highestRank)
                {
                    const int playerIndex = activePlayerIndexes[i];
                    const int livesLost = dealtCards[i].rankName == "Ace" ? 2 : 1;

                    players[playerIndex].lives -= livesLost;
                    if (players[playerIndex].lives < 0)
                    {
                        players[playerIndex].lives = 0;
                    }
                    ++loserCount;
                }
            }

            if (loserCount > 1)
            {
                std::cout << "s";
            }

            std::cout << ": ";

            bool printedFirstLoser = false;
            for (int i = 0; i < static_cast<int>(dealtCards.size()); ++i)
            {
                if (dealtCards[i].rank == highestRank)
                {
                    const int playerIndex = activePlayerIndexes[i];
                    const int livesLost = dealtCards[i].rankName == "Ace" ? 2 : 1;

                    if (printedFirstLoser)
                    {
                        std::cout << ", ";
                    }
                    std::cout << players[playerIndex].name << " (-" << livesLost << " ";
                    std::cout << (livesLost == 1 ? "life" : "lives") << ")";
                    printedFirstLoser = true;
                }
            }

            int playersLeft = 0;
            std::cout << "\nLives remaining: ";
            for (int i = 0; i < static_cast<int>(players.size()); ++i)
            {
                if (i > 0)
                {
                    std::cout << ", ";
                }
                std::cout << players[i].name << ": " << players[i].lives;
                if (players[i].lives != 0)
                {
                    playersLeft++;
                }
            }
            std::cout << "\n";

            if (playersLeft == 0 || playersLeft == 1)
            {
                break;
            }

            startingPlayerIndex = (startingPlayerIndex + 1) % static_cast<int>(players.size());
        } // end of one game loop

        std::string winner;
        int winnerLives = 0;
        int winnerIndex = -1;

        std::cout << "\nFinal Scores\n";
        std::cout << "--------------------\n";
        for (int i = 0; i < static_cast<int>(players.size()); ++i)
        {
            const Player& player = players[i];
            std::cout << player.name << ": " << player.lives << " ";
            if (player.lives == 1)
            {
                std::cout << "life";
            }
            else
            {
                std::cout << "lives";
            }
            if (player.lives > 0)
            {
                winner = player.name;
                winnerLives = player.lives;
                winnerIndex = i;
            }
            std::cout << "\n";
        }

        // Check to see if there was a winner
        if (winner == "")
        {
            std::cout << "\n There was no winner this game";
            noWinnerCount++;
        }
        else
        {
            std::cout << "\nWinner is " << winner;
            if (winnerLives == 4)
            {
                fullLifeWinCount++;
            }

            if (winnerIndex >= 0)
            {
                winCounts[winnerIndex]++;
            }
        }

        std::cout << "\n";
    } // end of number of games loop

    std::cout << "\nFull-life wins: " << fullLifeWinCount << "\n";
    std::cout << "Games with no winner: " << noWinnerCount << "\n";
    std::cout << "Wins by player:\n";
    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        std::cout << players[i].name << ": " << winCounts[i] << "\n";
    }

    std::ofstream resultsFile("results.txt");
    if (!resultsFile)
    {
        std::cout << "Could not write results.txt.\n";
        return 1;
    }

    resultsFile << "Number of players: " << players.size() << "\n";
    resultsFile << "Full-life wins: " << fullLifeWinCount << "\n";
    resultsFile << "Games with no winner: " << noWinnerCount << "\n";
    resultsFile << "Wins by player:\n";
    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        resultsFile << players[i].name << ": " << winCounts[i] << "\n";
    }

    return 0;
}
