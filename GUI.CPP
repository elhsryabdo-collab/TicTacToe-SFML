#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <optional>
#include <array>
#include <string>
#include <cstdlib>
#include <ctime>
#include <limits>
#include <memory>
#include <algorithm>
#include <utility>

// =====================================================
// ENUMS
// =====================================================

enum class Screen
{
Menu,
ModeSelect,
DifficultySelect,
Setup,
Game,
Scoreboard
};

enum class Difficulty
{
Easy,
Medium,
Hard
};

// =====================================================
// BUTTON
// =====================================================

struct Button
{
sf::FloatRect area;

Button(float x, float y, float w, float h)
    : area({{x, y}, {w, h}})
{
}

bool contains(sf::Vector2f point) const
{
    return area.contains(point);
}
};

// =====================================================
// TEXT
// =====================================================

void drawText(
sf::RenderWindow& window,
sf::Font& font,
const std::string& message,
unsigned int size,
float x,
float y,
sf::Color color)
{
sf::Text text(font, message, size);
text.setFillColor(color);

auto bounds = text.getLocalBounds();

text.setOrigin({
    bounds.position.x + bounds.size.x / 2.f,
    bounds.position.y + bounds.size.y / 2.f
});

text.setPosition({x, y});
window.draw(text);
}

// =====================================================
// BUTTON DESIGN
// =====================================================

void drawButton(
sf::RenderWindow& window,
sf::Font& font,
const std::string& label,
float x,
float y,
float w,
float h,
bool selected = false)
{
sf::Vector2i mousePosition = sf::Mouse::getPosition(window);

sf::Vector2f mouse(
    static_cast<float>(mousePosition.x),
    static_cast<float>(mousePosition.y)
);

bool hovered =
    sf::FloatRect({{x, y}, {w, h}}).contains(mouse);

sf::RectangleShape button({w, h});
button.setPosition({x, y});

button.setFillColor(
    selected
        ? sf::Color(25, 125, 145)
        : hovered
            ? sf::Color(55, 115, 165)
            : sf::Color(35, 50, 75)
);

button.setOutlineThickness(2);

button.setOutlineColor(
    selected
        ? sf::Color(100, 240, 220)
        : hovered
            ? sf::Color(100, 210, 255)
            : sf::Color(70, 125, 180)
);

window.draw(button);

drawText(
    window, font, label, 20,
    x + w / 2.f,
    y + h / 2.f,
    sf::Color::White
);
}

// =====================================================
// BOARD CLASS
// =====================================================

class Board
{
private:
std::array<char, 9> cells;

const int winningLines[8][3] =
{
    {0,1,2},
    {3,4,5},
    {6,7,8},
    {0,3,6},
    {1,4,7},
    {2,5,8},
    {0,4,8},
    {2,4,6}
};
public:
Board()
{
reset();
}

void reset()
{
    cells.fill(' ');
}

char getCell(int index) const
{
    if (index < 0 || index >= 9)
        return ' ';

    return cells[index];
}

bool placeMark(int index, char symbol)
{
    if (index < 0 || index >= 9)
        return false;

    if (symbol != 'X' && symbol != 'O')
        return false;

    if (cells[index] != ' ')
        return false;

    cells[index] = symbol;
    return true;
}

void clearCell(int index)
{
    if (index >= 0 && index < 9)
        cells[index] = ' ';
}

char checkWinner() const
{
    for (const auto& line : winningLines)
    {
        if (
            cells[line[0]] != ' ' &&
            cells[line[0]] == cells[line[1]] &&
            cells[line[1]] == cells[line[2]]
        )
        {
            return cells[line[0]];
        }
    }

    return ' ';
}

bool isFull() const
{
    for (char cell : cells)
    {
        if (cell == ' ')
            return false;
    }

    return true;
}
};

// =====================================================
// STRATEGY INTERFACE
// =====================================================

class Strategy
{
public:
virtual ~Strategy() = default;

virtual int chooseMove(
    Board& board,
    char computerSymbol) = 0;
};

// =====================================================
// EASY STRATEGY
// =====================================================
class RandomStrategy : public Strategy
{
public:
int chooseMove(
Board& board,
char computerSymbol) override
{
int emptyCells[9];
int count = 0;

    for (int i = 0; i < 9; i++)
    {
        if (board.getCell(i) == ' ')
            emptyCells[count++] = i;
    }

    if (count == 0)
        return -1;

    return emptyCells[std::rand() % count];
}
};

// =====================================================
// MEDIUM STRATEGY
// =====================================================

class MediumStrategy : public Strategy
{
private:
int findWinningMove(Board& board, char symbol)
{
for (int i = 0; i < 9; i++)
{
if (board.getCell(i) == ' ')
{
board.placeMark(i, symbol);

            bool winning = board.checkWinner() == symbol;

            board.clearCell(i);

            if (winning)
                return i;
        }
    }

    return -1;
}
public:
int chooseMove(
Board& board,
char computerSymbol) override
{
if (computerSymbol != 'X' && computerSymbol != 'O')
return -1;

    char humanSymbol =
        computerSymbol == 'X' ? 'O' : 'X';

    int move = findWinningMove(board, computerSymbol);

    if (move != -1)
        return move;

    move = findWinningMove(board, humanSymbol);

    if (move != -1)
        return move;

    RandomStrategy random;
    return random.chooseMove(board, computerSymbol);
}
};

// =====================================================
// HARD STRATEGY - MINIMAX
// =====================================================

class MinimaxStrategy : public Strategy
{
private:
int minimax(
Board& board,
char computerSymbol,
bool computerTurn,
int depth)
{
char winner = board.checkWinner();

    char humanSymbol =
        computerSymbol == 'X' ? 'O' : 'X';

    if (winner == computerSymbol)
        return 10 - depth;

    if (winner == humanSymbol)
        return depth - 10;

    if (board.isFull())
        return 0;

    if (computerTurn)
    {
        int bestScore = std::numeric_limits<int>::min();

        for (int i = 0; i < 9; i++)
        {
            if (board.getCell(i) == ' ')
            {
                board.placeMark(i, computerSymbol);

                int score = minimax(
                    board,
                    computerSymbol,
                    false,
                    depth + 1
                );

                board.clearCell(i);

                bestScore = std::max(bestScore, score);
            }
        }

        return bestScore;
    }

    int bestScore = std::numeric_limits<int>::max();

    for (int i = 0; i < 9; i++)
    {
        if (board.getCell(i) == ' ')
        {
            board.placeMark(i, humanSymbol);

            int score = minimax(
                board,
                computerSymbol,
                true,
                depth + 1
            );

            board.clearCell(i);

            bestScore = std::min(bestScore, score);
        }
    }

    return bestScore;
}
public:
int chooseMove(
Board& board,
char computerSymbol) override
{
if (computerSymbol != 'X' && computerSymbol != 'O')
return -1;

    int bestScore = std::numeric_limits<int>::min();
    int bestMove = -1;

    for (int i = 0; i < 9; i++)
    {
        if (board.getCell(i) == ' ')
        {
            board.placeMark(i, computerSymbol);

            int score = minimax(
                board,
                computerSymbol,
                false,
                0
            );

            board.clearCell(i);

            if (score > bestScore)
            {
                bestScore = score;
                bestMove = i;
            }
        }
    }

    return bestMove;
}
};

// =====================================================
// ABSTRACT PLAYER
// =====================================================

class Player
{
protected:
char symbol;

public:
explicit Player(char playerSymbol)
: symbol(playerSymbol)
{
}

virtual ~Player() = default;

char getSymbol() const
{
    return symbol;
}

virtual int chooseMove(Board& board) = 0;

virtual bool isComputer() const = 0;
};

// =====================================================
// HUMAN PLAYER
// =====================================================

class HumanPlayer : public Player
{
public:
explicit HumanPlayer(char playerSymbol)
: Player(playerSymbol)
{
}

int chooseMove(Board& board) override
{
    // Human moves are received through mouse input.
    return -1;
}

bool isComputer() const override
{
    return false;
}
};

// =====================================================
// COMPUTER PLAYER
// =====================================================

class ComputerPlayer : public Player
{
private:
std::unique_ptr<Strategy> strategy;

public:
ComputerPlayer(
char playerSymbol,
std::unique_ptr<Strategy> computerStrategy)
: Player(playerSymbol),
strategy(std::move(computerStrategy))
{
}

int chooseMove(Board& board) override
{
    if (!strategy)
        return -1;

    return strategy->chooseMove(board, symbol);
}

bool isComputer() const override
{
    return true;
}
};

// =====================================================
// GAME CLASS
// =====================================================

class Game
{
private:
Board board;

std::unique_ptr<Player> playerX;
std::unique_ptr<Player> playerO;

char currentTurn = 'X';
char firstSymbol = 'X';
char humanSymbol = 'X';

bool vsComputer = false;
bool gameOver = false;

std::string result;

int scoreX = 0;
int scoreO = 0;
int draws = 0;

Player* getPlayer(char symbol)
{
    return symbol == 'X'
        ? playerX.get()
        : playerO.get();
}

void checkGameResult()
{
    char winner = board.checkWinner();

    if (winner == 'X')
    {
        gameOver = true;
        result = "X WINS!";
        scoreX++;
    }
    else if (winner == 'O')
    {
        gameOver = true;
        result = "O WINS!";
        scoreO++;
    }
    else if (board.isFull())
    {
        gameOver = true;
        result = "DRAW!";
        draws++;
    }
}
public:
Game() = default;

bool setup(
    bool computerMode,
    char selectedSymbol,
    char startingSymbol,
    Difficulty difficulty)
{
    if (selectedSymbol != 'X' && selectedSymbol != 'O')
        return false;

    if (startingSymbol != 'X' && startingSymbol != 'O')
        return false;

    vsComputer = computerMode;
    humanSymbol = selectedSymbol;

    firstSymbol = startingSymbol;
    currentTurn = firstSymbol;

    board.reset();
    gameOver = false;
    result.clear();

    playerX.reset();
    playerO.reset();

    if (vsComputer)
    {
        char computerSymbol =
            selectedSymbol == 'X' ? 'O' : 'X';

        std::unique_ptr<Strategy> strategy;

        if (difficulty == Difficulty::Easy)
            strategy = std::make_unique<RandomStrategy>();
        else if (difficulty == Difficulty::Medium)
            strategy = std::make_unique<MediumStrategy>();
        else
            strategy = std::make_unique<MinimaxStrategy>();

        if (selectedSymbol == 'X')
        {
            playerX = std::make_unique<HumanPlayer>('X');

            playerO = std::make_unique<ComputerPlayer>(
                computerSymbol,
                std::move(strategy)
            );
        }
        else
        {
            playerO = std::make_unique<HumanPlayer>('O');

            playerX = std::make_unique<ComputerPlayer>(
                computerSymbol,
                std::move(strategy)
            );
        }
    }
    else
    {
        playerX = std::make_unique<HumanPlayer>('X');
        playerO = std::make_unique<HumanPlayer>('O');
    }

    return true;
}

void newRound()
{
    board.reset();
    gameOver = false;
    result.clear();
    currentTurn = firstSymbol;
}

bool makeMove(int index)
{
    if (gameOver)
        return false;

    if (!board.placeMark(index, currentTurn))
        return false;

    checkGameResult();

    if (!gameOver)
    {
        currentTurn =
            currentTurn == 'X' ? 'O' : 'X';
    }

    return true;
}

bool computerMove()
{
    if (gameOver || !isComputerTurn())
        return false;

    Player* computer = getPlayer(currentTurn);

    if (computer == nullptr)
        return false;

    int move = computer->chooseMove(board);

    if (move < 0 || move >= 9)
    return false;

    return makeMove(move);
}

void resetScore()
{
    scoreX = 0;
    scoreO = 0;
    draws = 0;
}

char getCell(int index) const
{
    return board.getCell(index);
}

char getCurrentTurn() const
{
    return currentTurn;
}

char getHumanSymbol() const
{
    return humanSymbol;
}

bool isGameOver() const
{
    return gameOver;
}

bool isComputerTurn() const
{
    if (!vsComputer || gameOver)
        return false;

    Player* current =
        currentTurn == 'X' ? playerX.get() : playerO.get();

    return current != nullptr && current->isComputer();
}

bool isVsComputer() const
{
    return vsComputer;
}

const std::string& getResult() const
{
    return result;
}

int getScoreX() const
{
    return scoreX;
}

int getScoreO() const
{
    return scoreO;
}

int getDraws() const
{
    return draws;
}

bool didComputerWin() const
{
    if (!vsComputer || !gameOver)
        return false;

    char winner = board.checkWinner();

    return winner != ' ' && winner != humanSymbol;
}
};

// =====================================================
// MAIN
// =====================================================

int main()
{
std::srand(static_cast<unsigned int>(std::time(nullptr)));

sf::RenderWindow window(
    sf::VideoMode({800u, 600u}),
    "Tic Tac Toe - X O"
);

window.setFramerateLimit(60);

// FONT

sf::Font font;

if (!font.openFromFile("arial.ttf"))
{
    return 1;
}

// AUDIO
// Sound files are optional. The game can run without them.

sf::SoundBuffer moveBuffer;
sf::SoundBuffer winBuffer;
sf::SoundBuffer loseBuffer;
sf::SoundBuffer drawBuffer;

bool moveLoaded = moveBuffer.loadFromFile("sounds/move.wav");
bool winLoaded = winBuffer.loadFromFile("sounds/win.wav");
bool loseLoaded = loseBuffer.loadFromFile("sounds/lose.wav");
bool drawLoaded = drawBuffer.loadFromFile("sounds/draw.wav");

std::optional<sf::Sound> moveSound;
std::optional<sf::Sound> winSound;
std::optional<sf::Sound> loseSound;
std::optional<sf::Sound> drawSound;
std::optional<sf::Sound> clickSound;

if (moveLoaded)
{
    moveSound.emplace(moveBuffer);
    clickSound.emplace(moveBuffer);
}

if (winLoaded)
    winSound.emplace(winBuffer);

if (loseLoaded)
    loseSound.emplace(loseBuffer);

if (drawLoaded)
    drawSound.emplace(drawBuffer);

// GAME SETTINGS

Game game;

Screen screen = Screen::Menu;
Difficulty difficulty = Difficulty::Easy;

bool vsComputer = false;
char selectedSymbol = 'X';
bool humanStarts = true;

bool previousGameOver = false;

// BUTTONS

Button startButton(280, 240, 240, 60);
Button scoreButton(280, 325, 240, 60);
Button exitButton(280, 410, 240, 60);

Button pvpButton(230, 250, 340, 65);
Button pvcButton(230, 345, 340, 65);
Button modeBackButton(280, 450, 240, 50);

Button easyButton(280, 210, 240, 55);
Button mediumButton(280, 285, 240, 55);
Button hardButton(280, 360, 240, 55);
Button difficultyBackButton(280, 450, 240, 50);

Button symbolXButton(210, 225, 170, 60);
Button symbolOButton(420, 225, 170, 60);

Button humanStartButton(210, 340, 170, 60);
Button otherStartButton(420, 340, 170, 60);

Button confirmButton(280, 440, 240, 55);
Button setupBackButton(280, 510, 240, 45);

Button restartButton(250, 510, 140, 50);
Button menuButton(420, 510, 140, 50);

Button resetScoreButton(250, 430, 140, 55);
Button backButton(420, 430, 140, 55);

// =================================================
// GAME LOOP
// =================================================

while (window.isOpen())
{
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }

        if (const auto* mouse =
            event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mouse->button != sf::Mouse::Button::Left)
                continue;

            sf::Vector2f point(
                static_cast<float>(mouse->position.x),
                static_cast<float>(mouse->position.y)
            );

            // BUTTON CLICK SOUND

            bool clickedButton = false;

            if (screen == Screen::Menu)
            {
                clickedButton =
                    startButton.contains(point) ||
                    scoreButton.contains(point) ||
                    exitButton.contains(point);
            }
            else if (screen == Screen::ModeSelect)
            {
                clickedButton =
                    pvpButton.contains(point) ||
                    pvcButton.contains(point) ||
                    modeBackButton.contains(point);
            }
            else if (screen == Screen::DifficultySelect)
            {
                clickedButton =
                    easyButton.contains(point) ||
                    mediumButton.contains(point) ||
                    hardButton.contains(point) ||
                    difficultyBackButton.contains(point);
            }
            else if (screen == Screen::Setup)
            {
                clickedButton =
                    symbolXButton.contains(point) ||
                    symbolOButton.contains(point) ||
                    humanStartButton.contains(point) ||
                    otherStartButton.contains(point) ||
                    confirmButton.contains(point) ||
                    setupBackButton.contains(point);
            }
            else if (screen == Screen::Scoreboard)
            {
                clickedButton =
                    resetScoreButton.contains(point) ||
                    backButton.contains(point);
            }
            else if (screen == Screen::Game)
            {
                clickedButton =
                    restartButton.contains(point) ||
                    menuButton.contains(point);
            }

            if (clickedButton && clickSound)
                clickSound->play();

            // MAIN MENU

            if (screen == Screen::Menu)
            {
                if (startButton.contains(point))
                {
                    screen = Screen::ModeSelect;
                }
                else if (scoreButton.contains(point))
                {
                    screen = Screen::Scoreboard;
                }
                else if (exitButton.contains(point))
                {
                    window.close();
                }
            }

            // MODE SELECTION

            else if (screen == Screen::ModeSelect)
            {
                if (pvpButton.contains(point))
                {
                    vsComputer = false;
                    selectedSymbol = 'X';
                    humanStarts = true;
                    screen = Screen::Setup;
                }
                else if (pvcButton.contains(point))
                {
                    vsComputer = true;
                    screen = Screen::DifficultySelect;
                }
                else if (modeBackButton.contains(point))
                {
                    screen = Screen::Menu;
                }
            }

            // DIFFICULTY SELECTION

            else if (screen == Screen::DifficultySelect)
            {
                bool selected = false;

                if (easyButton.contains(point))
                {
                    difficulty = Difficulty::Easy;
                    selected = true;
                }
                else if (mediumButton.contains(point))
                {
                    difficulty = Difficulty::Medium;
                    selected = true;
                }
                else if (hardButton.contains(point))
                {
                    difficulty = Difficulty::Hard;
                    selected = true;
                }
                else if (difficultyBackButton.contains(point))
                {
                    screen = Screen::ModeSelect;
                }

                if (selected)
                {
                    selectedSymbol = 'X';
                    humanStarts = true;
                    screen = Screen::Setup;
                }
            }

            // PLAYER SETUP

            else if (screen == Screen::Setup)
            {
                if (symbolXButton.contains(point))
                {
                    selectedSymbol = 'X';
                }
                else if (symbolOButton.contains(point))
                {
                    selectedSymbol = 'O';
                }
                else if (humanStartButton.contains(point))
                {
                    humanStarts = true;
                }
                else if (otherStartButton.contains(point))
                {
                    humanStarts = false;
                }
                else if (confirmButton.contains(point))
                {
                    char otherSymbol =
                        selectedSymbol == 'X' ? 'O' : 'X';

                    char firstSymbol =
                        humanStarts ? selectedSymbol : otherSymbol;

                    if (game.setup(
                        vsComputer,
                        selectedSymbol,
                        firstSymbol,
                        difficulty))
                    {
                        previousGameOver = false;
                        screen = Screen::Game;
                    }
                }
                else if (setupBackButton.contains(point))
                {
                    screen = vsComputer
                        ? Screen::DifficultySelect
                        : Screen::ModeSelect;
                }
            }

            // SCOREBOARD

            else if (screen == Screen::Scoreboard)
            {
                if (resetScoreButton.contains(point))
                {
                    game.resetScore();
                }
                else if (backButton.contains(point))
                {
                    screen = Screen::Menu;
                }
            }

            // GAME

            else if (screen == Screen::Game)
            {
                if (restartButton.contains(point))
                {
                    game.newRound();
                    previousGameOver = false;
                }
                else if (menuButton.contains(point))
                {
                    screen = Screen::Menu;
                }
                else if (
                    !game.isGameOver() &&
                    !game.isComputerTurn() &&
                    point.x >= 250 && point.x < 550 &&
                    point.y >= 145 && point.y < 445
                )
                {
                    int col = static_cast<int>(
                        (point.x - 250) / 100
                    );

                    int row = static_cast<int>(
                        (point.y - 145) / 100
                    );

                    int index = row * 3 + col;

                    if (game.makeMove(index))
                    {
                        if (moveSound)
                            moveSound->play();
                    }
                }
            }
        }
    }

    // COMPUTER TURN

    if (
        screen == Screen::Game &&
        !game.isGameOver() &&
        game.isComputerTurn()
    )
    {
        if (game.computerMove())
        {
            if (moveSound)
                moveSound->play();
        }
    }

    // RESULT SOUND

    if (
        screen == Screen::Game &&
        game.isGameOver() &&
        !previousGameOver
    )
    {
        if (game.getResult() == "DRAW!")
        {
            if (drawSound)
                drawSound->play();
        }
        else if (game.didComputerWin())
        {
            if (loseSound)
                loseSound->play();
        }
        else
        {
            if (winSound)
                winSound->play();
        }

        previousGameOver = true;
    }

    // DRAWING

    window.clear(sf::Color(20, 27, 43));

    // MAIN MENU

    if (screen == Screen::Menu)
    {
        drawText(
            window, font, "TIC TAC TOE",
            52, 400, 115,
            sf::Color(90, 190, 255)
        );

        drawText(
            window, font, "THE CLASSIC X-O GAME",
            19, 400, 175,
            sf::Color(180, 190, 210)
        );

        drawButton(window, font, "START GAME", 280, 240, 240, 60);
        drawButton(window, font, "SCOREBOARD", 280, 325, 240, 60);
        drawButton(window, font, "EXIT", 280, 410, 240, 60);
    }

    // MODE SELECTION

    else if (screen == Screen::ModeSelect)
    {
        drawText(
            window, font, "CHOOSE GAME MODE",
            38, 400, 130,
            sf::Color(90, 190, 255)
        );

        drawText(
            window, font, "How do you want to play?",
            20, 400, 195,
            sf::Color(190, 200, 215)
        );

        drawButton(window, font, "PLAYER VS PLAYER", 230, 250, 340, 65);
        drawButton(window, font, "PLAYER VS COMPUTER", 230, 345, 340, 65);
        drawButton(window, font, "BACK", 280, 450, 240, 50);
    }

    // DIFFICULTY SELECTION

    else if (screen == Screen::DifficultySelect)
    {
        drawText(
            window, font, "CHOOSE DIFFICULTY",
            38, 400, 115,
            sf::Color(90, 190, 255)
        );

        drawText(
            window, font, "Select your challenge",
            20, 400, 165,
            sf::Color(190, 200, 215)
        );

        drawButton(
            window, font, "EASY", 280, 210, 240, 55,
            difficulty == Difficulty::Easy
        );

        drawButton(
            window, font, "MEDIUM", 280, 285, 240, 55,
            difficulty == Difficulty::Medium
        );

        drawButton(
            window, font, "HARD", 280, 360, 240, 55,
            difficulty == Difficulty::Hard
        );

        drawButton(window, font, "BACK", 280, 450, 240, 50);
    }

    // SETUP SCREEN

    else if (screen == Screen::Setup)
    {
        drawText(
            window, font, "GAME SETUP",
            40, 400, 100,
            sf::Color(90, 190, 255)
        );

        drawText(
            window,
            font,
            vsComputer ? "Choose your symbol" : "Choose Player 1 symbol",
            22, 400, 175,
            sf::Color::White
        );

        drawButton(
            window, font, "X", 210, 225, 170, 60,
            selectedSymbol == 'X'
        );

        drawButton(
            window, font, "O", 420, 225, 170, 60,
            selectedSymbol == 'O'
        );

        drawText(
            window, font, "Who starts?",
            22, 400, 305,
            sf::Color::White
        );

        drawButton(
            window,
            font,
            vsComputer ? "YOU START" : "PLAYER 1",
            210, 340, 170, 60,
            humanStarts
        );

        drawButton(
            window,
            font,
            vsComputer ? "COMPUTER" : "PLAYER 2",
            420, 340, 170, 60,
            !humanStarts
        );

        drawButton(window, font, "START", 280, 440, 240, 55);
        drawButton(window, font, "BACK", 280, 510, 240, 45);
    }

    // SCOREBOARD

    else if (screen == Screen::Scoreboard)
    {
        drawText(
            window, font, "SCOREBOARD",
            45, 400, 110,
            sf::Color(90, 190, 255)
        );

        drawText(
            window,
            font,
            "Player X: " + std::to_string(game.getScoreX()),
            30, 400, 230,
            sf::Color(80, 190, 255)
        );

        drawText(
            window,
            font,
            "Player O: " + std::to_string(game.getScoreO()),
            30, 400, 290,
            sf::Color(255, 160, 100)
        );

        drawText(
            window,
            font,
            "Draws: " + std::to_string(game.getDraws()),
            25, 400, 350,
            sf::Color(190, 200, 215)
        );

        drawButton(window, font, "RESET SCORE", 250, 430, 140, 55);
        drawButton(window, font, "BACK", 420, 430, 140, 55);
    }

    // GAME SCREEN

    else if (screen == Screen::Game)
    {
        drawText(
            window, font, "TIC TAC TOE",
            35, 400, 45,
            sf::Color(90, 190, 255)
        );

        if (game.isGameOver())
        {
            drawText(
                window, font, game.getResult(),
                25, 400, 100,
                sf::Color(255, 210, 90)
            );
        }
        else if (game.
            isVsComputer())
        {
            std::string turnText =
                game.isComputerTurn()
                    ? "COMPUTER TURN"
                    : std::string("YOUR TURN (") +
                        game.getHumanSymbol() + ")";

            drawText(
                window, font, turnText,
                23, 400, 100,
                sf::Color::White
            );
        }
        else
        {
            drawText(
                window,
                font,
                std::string("TURN: ") + game.getCurrentTurn(),
                23, 400, 100,
                sf::Color::White
            );
        }

        // BOARD LINES

        for (int i = 1; i < 3; i++)
        {
            sf::RectangleShape vertical({4, 300});
            vertical.setPosition({250.f + i * 100.f, 145.f});
            vertical.setFillColor(sf::Color(90, 160, 220));
            window.draw(vertical);

            sf::RectangleShape horizontal({300, 4});
            horizontal.setPosition({250.f, 145.f + i * 100.f});
            horizontal.setFillColor(sf::Color(90, 160, 220));
            window.draw(horizontal);
        }

        // X AND O

        for (int i = 0; i < 9; i++)
        {
            char symbol = game.getCell(i);

            if (symbol != ' ')
            {
                int row = i / 3;
                int col = i % 3;

                sf::Color color =
                    symbol == 'X'
                        ? sf::Color(80, 190, 255)
                        : sf::Color(255, 160, 100);

                drawText(
                    window,
                    font,
                    std::string(1, symbol),
                    65,
                    300 + col * 100,
                    195 + row * 100,
                    color
                );
            }
        }

        drawButton(window, font, "RESTART", 250, 510, 140, 50);
        drawButton(window, font, "MENU", 420, 510, 140, 50);
    }

    window.display();
}

return 0;
}