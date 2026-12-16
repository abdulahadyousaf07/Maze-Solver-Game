#include <iostream>
#include <vector>
#include <stack>
#include <queue>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <chrono>
#include <cctype>
#include <sstream>
#include <fstream>
#include <iomanip>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

using namespace std;

struct Position
{
    int row;
    int col;
};

struct Result
{
    string name;
    vector<Position> path;
    vector<Position> explored;
    double time;
};

struct Score
{
    string name;
    int moves;
    int optimal;
};

vector<Score> leaderboard;

// Files Function

const string LEADERBOARD_FILE = "leaderboard.csv";

void loadLeaderboard()
{
    ifstream file(LEADERBOARD_FILE);

    if (!file)
    {
        return;
    }

    string line;

    while (getline(file, line))
    {
        size_t second = line.rfind(',');

        if (second == string::npos || second == 0)
        {
            continue;
        }

        size_t first = line.rfind(',', second - 1);

        if (first == string::npos)
        {
            continue;
        }

        Score score;

        stringstream movesText(line.substr(first + 1, second - first - 1));
        stringstream optimalText(line.substr(second + 1));

        if (!(movesText >> score.moves) || !(optimalText >> score.optimal))
        {
            continue;
        }

        string name = line.substr(0, first);

        if (name.length() >= 2 && name.front() == '"' && name.back() == '"')
        {
            name = name.substr(1, name.length() - 2);

            size_t pos = 0;

            while ((pos = name.find("\"\"", pos)) != string::npos)
            {
                name.erase(pos, 1);
                pos++;
            }
        }

        score.name = name;

        leaderboard.push_back(score);
    }
}


void saveLeaderboard()
{
    ofstream file(LEADERBOARD_FILE);

    if (!file)
    {
        cout << "\nCould not save the leaderboard!\n";
        return;
    }

    file << "Name,Moves,Optimal\n";

    for (size_t i = 0; i < leaderboard.size(); i++)
    {
        file << '"';

        for (char c : leaderboard[i].name)
        {
            if (c == '"')
            {
                file << '"';
            }

            file << c;
        }

        file << "\"," << leaderboard[i].moves
             << "," << leaderboard[i].optimal << "\n";
    }
}

const string RESET   = "\033[0m";
const string RED     = "\033[1;31m";
const string GREEN   = "\033[1;32m";
const string YELLOW  = "\033[1;33m";
const string MAGENTA = "\033[1;35m";
const string CYAN    = "\033[1;36m";
const string WHITE   = "\033[1;37m";

const string WALL_BG   = "\033[44m";
const string PLAYER_BG = "\033[1;30;43m";
const string START_BG  = "\033[1;30;42m";
const string GOAL_BG   = "\033[1;37;41m";


void setupConsole()
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (GetConsoleMode(out, &mode))
    {
        SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}


void getConsoleSize(int &width, int &height)
{
    width = 80;
    height = 25;

    CONSOLE_SCREEN_BUFFER_INFO info;

    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info))
    {
        width = info.srWindow.Right - info.srWindow.Left + 1;
        height = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
}


int readKey()
{
    cout.flush();

    int key = _getch();

    if (key == 0 || key == 224)
    {
        _getch();
        return 0;
    }

    if (key == 3)
    {
        return -1;
    }

    return key;
}

void flushInput()
{
    while (_kbhit())
    {
        _getch();
    }
}

int visibleLength(const string &text)
{
    int length = 0;

    for (size_t i = 0; i < text.length(); i++)
    {
        if (text[i] == '\033')
        {
            while (i < text.length() && text[i] != 'm')
            {
                i++;
            }
        }
        else
        {
            length++;
        }
    }

    return length;
}

void showScreen(const vector<string> &lines)
{
    int width, height;
    getConsoleSize(width, height);

    string frame = "\033[2J\033[3J\033[H";

    int top = max(0, (height - (int)lines.size()) / 2);

    frame += string(top, '\n');

    for (size_t i = 0; i < lines.size(); i++)
    {
        int left = max(0, (width - visibleLength(lines[i])) / 2);

        frame += string(left, ' ') + lines[i];

        if (i + 1 < lines.size())
        {
            frame += '\n';
        }
    }

    cout << frame << flush;
}

int chooseOption(string title, const vector<string> &options)
{
    const int inside = 30;
    string border = CYAN + "+" + string(inside, '=') + "+" + RESET;
    string side = CYAN + "|" + RESET;

    vector<string> lines;

    int before = (inside - (int)title.length()) / 2;
    int after = inside - (int)title.length() - before;

    lines.push_back(border);
    lines.push_back(side + string(before, ' ') + YELLOW + title + RESET +
                    string(after, ' ') + side);
    lines.push_back(border);

    for (size_t i = 0; i < options.size(); i++)
    {
        string text = "      " + to_string(i + 1) + ". " + options[i];

        lines.push_back(side + WHITE + text +
                        string(inside - text.length(), ' ') + RESET + side);
    }

    lines.push_back(border);
    lines.push_back("");
    lines.push_back("");
    lines.push_back(GREEN + "Enter choice: " + RESET);

    while (true)
    {
        showScreen(lines);

        string line;

        if (!getline(cin, line))
        {
            return -1;
        }

        stringstream ss(line);
        int choice;
        char extra;

        if ((ss >> choice) && !(ss >> extra) &&
            choice >= 1 && choice <= (int)options.size())
        {
            return choice;
        }

        lines[lines.size() - 2] = RED + "Invalid input! Enter a number from 1 to " + to_string(options.size()) + "." + RESET;
    }
}

void pauseForEnter()
{
    string pause;
    getline(cin, pause);
}

bool readCommand(string &input)
{
    input = "";

    while (true)
    {
        int key = readKey();

        if (key == -1)
        {
            return false;
        }

        if (input.empty() && key != 0 &&
            string("wasdWASD").find((char)key) != string::npos)
        {
            input = string(1, (char)key);
            return true;
        }

        if (key == '\r' || key == '\n')
        {
            return true;
        }

        if (key == 8 || key == 127)
        {
            if (!input.empty())
            {
                input.erase(input.length() - 1);
                cout << "\b \b";
            }
        }
        else if (key >= 32 && key < 127)
        {
            input += (char)key;
            cout << (char)key;
        }
    }
}


int rowChange[4] = {-1, 1, 0, 0};
int colChange[4] = {0, 0, -1, 1};


class Maze
{
public:

    int rows;
    int cols;

    vector<string> grid;

    Position start;
    Position goal;

    Maze(int r, int c)
    {
        rows = r;
        cols = c;

        grid.resize(rows);

        generateMaze();
    }


    bool isOpen(int r, int c)
    {
        if (r < 0 || r >= rows)
        {
            return false;
        }

        if (c < 0 || c >= cols)
        {
            return false;
        }

        if (grid[r][c] == '#')
        {
            return false;
        }

        return true;
    }


    void generateMaze()
    {

        for (int i = 0; i < rows; i++)
        {
            grid[i] = string(cols, '#');
        }


        vector<vector<bool>> visited(rows, vector<bool>(cols, false));

        stack<Position> s;

        Position current;

        current.row = 1;
        current.col = 1;


        grid[1][1] = ' ';
        visited[1][1] = true;

        s.push(current);


        while (!s.empty())
        {
            current = s.top();


            vector<int> directions;

            for (int i = 0; i < 4; i++)
            {
                int nr = current.row + 2 * rowChange[i];
                int nc = current.col + 2 * colChange[i];


                if (nr > 0 && nr < rows - 1 &&
                    nc > 0 && nc < cols - 1)
                {
                    if (visited[nr][nc] == false)
                    {
                        directions.push_back(i);
                    }
                }
            }


            if (directions.empty())
            {
                s.pop();
            }
            else
            {

                int randomIndex = rand() % directions.size();

                int d = directions[randomIndex];


                int nr = current.row + 2 * rowChange[d];
                int nc = current.col + 2 * colChange[d];


                int wallRow = current.row + rowChange[d];
                int wallCol = current.col + colChange[d];

                grid[wallRow][wallCol] = ' ';


                grid[nr][nc] = ' ';

                visited[nr][nc] = true;

                Position next;

                next.row = nr;
                next.col = nc;

                s.push(next);
            }
        }


        int extra = (rows * cols) / 40;

        for (int i = 0; i < extra; i++)
        {
            int r = 1 + rand() % (rows - 2);
            int c = 1 + rand() % (cols - 2);

            if (grid[r][c] == '#')
            {
                if ((r % 2) != (c % 2))
                {
                    grid[r][c] = ' ';
                }
            }
        }


        start.row = 1;
        start.col = 1;

        goal.row = rows - 2;
        goal.col = cols - 2;
    }
};


vector<Position> buildPath(vector<vector<Position>> parent, Position start, Position goal)
{
    vector<Position> path;

    Position current = goal;


    while (current.row != start.row ||
           current.col != start.col)
    {
        path.push_back(current);

        current = parent[current.row][current.col];


        if (current.row == -1)
        {
            path.clear();
            return path;
        }
    }


    path.push_back(start);


    reverse(path.begin(), path.end());

    return path;
}



Result solveDFS(Maze &m, Position start, Position goal)
{

    auto startTime = chrono::steady_clock::now();

    Result result;

    result.name = "DFS";


    vector<vector<bool>> visited(
        m.rows, vector<bool>(m.cols, false)
    );


    vector<vector<Position>> parent(
        m.rows, vector<Position>(m.cols)
    );


    for (int i = 0; i < m.rows; i++)
    {
        for (int j = 0; j < m.cols; j++)
        {
            parent[i][j].row = -1;
            parent[i][j].col = -1;
        }
    }

    stack<Position> s;


    s.push(start);

    visited[start.row][start.col] = true;

    while (!s.empty())
    {
        Position current = s.top();

        s.pop();


        result.explored.push_back(current);


        if (current.row == goal.row &&
            current.col == goal.col)
        {
            result.path = buildPath(parent, start, goal);

            break;
        }


        for (int i = 0; i < 4; i++)
        {
            int nr = current.row + rowChange[i];
            int nc = current.col + colChange[i];

            if (m.isOpen(nr, nc) == true)
            {
                if (visited[nr][nc] == false)
                {
                    visited[nr][nc] = true;

                    parent[nr][nc] = current;

                    Position next;

                    next.row = nr;
                    next.col = nc;

                    s.push(next);
                }
            }
        }
    }


    auto endTime = chrono::steady_clock::now();

    result.time = chrono::duration<double, micro>(
        endTime - startTime).count();

    return result;
}


Result solveBFS(Maze &m, Position start, Position goal)
{
    auto startTime = chrono::steady_clock::now();

    Result result;

    result.name = "BFS";


    vector<vector<bool>> visited(
        m.rows, vector<bool>(m.cols, false)
    );

    // Store parent positions

    vector<vector<Position>> parent(
        m.rows, vector<Position>(m.cols)
    );


    for (int i = 0; i < m.rows; i++)
    {
        for (int j = 0; j < m.cols; j++)
        {
            parent[i][j].row = -1;
            parent[i][j].col = -1;
        }
    }

    queue<Position> q;


    q.push(start);

    visited[start.row][start.col] = true;

    while (!q.empty())
    {
        Position current = q.front();

        q.pop();


        result.explored.push_back(current);


        if (current.row == goal.row &&
            current.col == goal.col)
        {
            result.path = buildPath(parent, start, goal);

            break;
        }


        for (int i = 0; i < 4; i++)
        {
            int nr = current.row + rowChange[i];
            int nc = current.col + colChange[i];

            if (m.isOpen(nr, nc) == true)
            {
                if (visited[nr][nc] == false)
                {
                    visited[nr][nc] = true;

                    parent[nr][nc] = current;

                    Position next;

                    next.row = nr;
                    next.col = nc;

                    q.push(next);
                }
            }
        }
    }


    auto endTime = chrono::steady_clock::now();

    result.time = chrono::duration<double, micro>(
        endTime - startTime).count();

    return result;
}

vector<string> mazeLines(Maze &m, Position player, vector<Position> path = {}, vector<Position> explored = {}, bool showPlayer = true)
{

    vector<string> view = m.grid;


    for (size_t i = 0; i < explored.size(); i++)
    {
        Position p = explored[i];

        view[p.row][p.col] = ':';
    }


    for (size_t i = 0; i < path.size(); i++)
    {
        Position p = path[i];

        view[p.row][p.col] = '*';
    }


    view[m.start.row][m.start.col] = 'S';

    view[m.goal.row][m.goal.col] = 'E';


    if (showPlayer == true)
    {
        view[player.row][player.col] = '@';
    }


    int width, height;
    getConsoleSize(width, height);

    int cellWidth = (m.cols * 2 < width) ? 2 : 1;

    vector<string> lines;

    for (int i = 0; i < m.rows; i++)
    {
        string line;

        for (int j = 0; j < m.cols; j++)
        {
            char c = view[i][j];
            string color;
            char symbol = c;

            if (c == '#')
            {
                color = WALL_BG;
                symbol = ' ';
            }
            else if (c == '@')
            {
                color = PLAYER_BG;
            }
            else if (c == 'S')
            {
                color = START_BG;
            }
            else if (c == 'E')
            {
                color = GOAL_BG;
            }
            else if (c == '*')
            {
                color = YELLOW;
            }
            else if (c == ':')
            {
                color = MAGENTA;
            }

            line += color + string(cellWidth, symbol) + RESET;
        }

        lines.push_back(line);
    }

    return lines;
}

void showMazeScreen(string title, string info, const vector<string> &maze, string footer)
{
    vector<string> lines;

    lines.push_back(title);
    lines.push_back(info);
    lines.insert(lines.end(), maze.begin(), maze.end());
    lines.push_back(footer);

    showScreen(lines);
}



void showLeaderboard()
{

    for (int i = 0; i < leaderboard.size(); i++)
    {
        for (int j = 0; j < leaderboard.size() - i - 1; j++)
        {
            int score1 = leaderboard[j].moves -
                         leaderboard[j].optimal;

            int score2 = leaderboard[j + 1].moves -
                         leaderboard[j + 1].optimal;


            if (score1 > score2)
            {
                swap(leaderboard[j], leaderboard[j + 1]);
            }
        }
    }

    vector<string> lines;

    lines.push_back(YELLOW + "===== LEADERBOARD =====" + RESET);
    lines.push_back("");

    if (leaderboard.empty())
    {
        lines.push_back("No scores yet!");
    }
    else
    {

        for (size_t i = 0; i < leaderboard.size() && i < 5; i++)
        {
            stringstream row;

            row << i + 1 << ". " << left << setw(16)
                << leaderboard[i].name.substr(0, 15)
                << right << setw(4) << leaderboard[i].moves << " moves"
                << "  (Optimal: " << leaderboard[i].optimal << ")";

            lines.push_back((i == 0 ? GREEN : WHITE) + row.str() + RESET);
        }
    }

    lines.push_back("");
    lines.push_back(CYAN + "Press Enter..." + RESET);

    showScreen(lines);
    pauseForEnter();
}


void playGame(int size)
{
    Maze maze(size, size * 2 - 1);

    Position player = maze.start;


    stack<Position> history;

    int moves = 0;

    int hints = 0;


    Result best = solveBFS(
        maze, maze.start, maze.goal
    );

    string message = "Reach E!";

    while (true)
    {
        string info = WHITE + "Moves: " + to_string(moves) +
                      "   Undo Stack: " + to_string(history.size()) +
                      "   Hints: " + to_string(hints) + RESET;


        vector<string> view = mazeLines(maze, player);

        view.push_back(MAGENTA + message + RESET);
        view.push_back(GREEN + "WASD Move | U Undo, H Hint, V Solve, Q Quit + Enter" + RESET);

        showMazeScreen(
            CYAN + "===== MAZE SOLVER =====" + RESET,
            info,
            view,
            "Enter choice: "
        );

        string input;

        if (!readCommand(input))
        {
            return;
        }

        if (input.length() != 1)
        {
            message = "Invalid input! Enter one command character.";
            continue;
        }

        char ch = tolower(input[0]);


        if (ch == 'q')
        {
            return;
        }


        if (ch == 'u')
        {
            if (history.empty())
            {
                message = "Nothing to undo!";
            }
            else
            {

                player = history.top();

                history.pop();

                moves--;

                message = "Move undone!";
            }

            continue;
        }


        if (ch == 'h')
        {

            Result hint = solveBFS(
                maze, player, maze.goal
            );

            hints++;

            showMazeScreen(
                YELLOW + "===== HINT =====" + RESET,
                "Follow the * path",
                mazeLines(maze, player, hint.path),
                CYAN + "Press Enter to continue..." + RESET
            );

            pauseForEnter();

            continue;
        }


        if (ch == 'v')
        {

            Result solution = solveBFS(
                maze, player, maze.goal
            );

            showMazeScreen(
                YELLOW + "===== SHORTEST PATH =====" + RESET,
                "The * path leads to E",
                mazeLines(maze, player, solution.path),
                CYAN + "Press Enter..." + RESET
            );

            pauseForEnter();

            return;
        }


        int d = -1;

        if (ch == 'w')
        {
            d = 0;
        }
        else if (ch == 's')
        {
            d = 1;
        }
        else if (ch == 'a')
        {
            d = 2;
        }
        else if (ch == 'd')
        {
            d = 3;
        }


        if (d == -1)
        {
            message = "Invalid command!";

            continue;
        }


        int nr = player.row + rowChange[d];

        int nc = player.col + colChange[d];


        if (maze.isOpen(nr, nc) == false)
        {
            message = "You cannot move through a wall!";

            continue;
        }


        history.push(player);


        player.row = nr;

        player.col = nc;

        moves++;


        if (player.row == maze.goal.row &&
            player.col == maze.goal.col)
        {

            int optimal = best.path.size() - 1;

            showMazeScreen(
                GREEN + "===== YOU WIN! =====" + RESET,
                "Total Moves: " + to_string(moves) +
                "   Optimal Moves: " + to_string(optimal),
                mazeLines(maze, player),
                CYAN + "Press Enter..." + RESET
            );

            pauseForEnter();


            string name;

            flushInput();

            while (name.empty())
            {
                showScreen({
                    YELLOW + "===== SAVE YOUR SCORE =====" + RESET,
                    "",
                    "Type your name and press Enter",
                    "",
                    GREEN + "Name: " + RESET
                });

                if (!getline(cin, name))
                {
                    return;
                }
            }


            Score newScore;

            newScore.name = name;

            newScore.moves = moves + hints * 2;

            newScore.optimal = optimal;


            leaderboard.push_back(newScore);

            saveLeaderboard();

            showLeaderboard();

            return;
        }

        message = "";
    }
}



void compareSolvers(int size)
{

    Maze maze(size, size * 2 - 1);


    Result dfs = solveDFS(
        maze, maze.start, maze.goal
    );


    Result bfs = solveBFS(
        maze, maze.start, maze.goal
    );


    Result results[2] = {dfs, bfs};


    for (int i = 0; i < 2; i++)
    {
        showMazeScreen(
            YELLOW + "===== " + results[i].name + " =====" + RESET,
            "Explored cells: " + to_string(results[i].explored.size()) +
            "   Path length: " + to_string(results[i].path.size() - 1),
            mazeLines(
                maze,
                maze.start,
                results[i].path,
                results[i].explored,
                false
            ),
            CYAN + "Press Enter for next screen..." + RESET
        );

        pauseForEnter();
    }


    vector<string> lines;

    lines.push_back(YELLOW + "===== SOLVER COMPARISON =====" + RESET);
    lines.push_back("");

    stringstream header;

    header << left << setw(12) << "Algorithm" << setw(12) << "Explored"
           << setw(14) << "Path Length" << setw(12) << "Time";

    lines.push_back(CYAN + header.str() + RESET);

    for (int i = 0; i < 2; i++)
    {
        stringstream row, time;

        time << results[i].time << " us";

        row << left << setw(12) << results[i].name
            << setw(12) << results[i].explored.size()
            << setw(14) << results[i].path.size() - 1
            << setw(12) << time.str();

        lines.push_back(WHITE + row.str() + RESET);
    }

    lines.push_back("");
    lines.push_back("DFS uses Stack.");
    lines.push_back("BFS uses Queue.");
    lines.push_back("");
    lines.push_back(GREEN + "Press Enter..." + RESET);

    showScreen(lines);
    pauseForEnter();
}


int chooseSize()
{
    int choice = chooseOption("CHOOSE MAZE SIZE", {"Small", "Medium", "Large"});

    if (choice == -1)
    {
        return -1;
    }

    if (choice == 1)
    {
        return 11;
    }
    else if (choice == 2)
    {
        return 17;
    }
    else
    {
        return 25;
    }
}


int main()
{

    srand(time(0));


    loadLeaderboard();

    setupConsole();

    while (true)
    {
        int choice = chooseOption(
            "MAZE SOLVER",
            {"Play Maze", "Compare DFS and BFS", "Leaderboard", "Exit"}
        );

        if (choice == -1)
        {
            break;
        }


        if (choice == 1)
        {
            int size = chooseSize();

            if (size == -1)
            {
                break;
            }

            playGame(size);
        }


        else if (choice == 2)
        {
            int size = chooseSize();

            if (size == -1)
            {
                break;
            }

            compareSolvers(size);
        }


        else if (choice == 3)
        {
            showLeaderboard();
        }


        else if (choice == 4)
        {
            break;
        }
    }

    showScreen({YELLOW + "Thanks for playing!" + RESET});

    cout << endl;

    return 0;
}
