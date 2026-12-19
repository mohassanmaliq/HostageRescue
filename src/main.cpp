#include <SFML/Graphics.hpp>
#include <cmath>
#include <optional>
#include <string>

using namespace std;

const int numFloors = 4;
const int rows = 15;
const int cols = 20;
const float tileSize = 40.0f;
const int numHostages = 3;
const int numGuards = 3;

struct Player
{
    sf::Vector2f pos{0.0f, 0.0f};
    float radius = 12.0f;
    float speed = 180.0f;
    int floor = 0; // 0 = Floor 1, 3 = Floor 4
};

struct Hostage
{
    sf::Vector2f pos{0.0f, 0.0f};
    int floor = 0;
    float radius = 10.0f;
    float speed = 155.0f;
    int state = 0; // 0 = trapped, 1 = following, 2 = rescued
};

struct Guard
{
    sf::Vector2f pos{0.0f, 0.0f};
    sf::Vector2f startPos{0.0f, 0.0f};
    sf::Vector2f endPos{0.0f, 0.0f};
    int floor = 0;
    float radius = 12.0f;
    float detectRadius = 65.0f;
    float speed = 90.0f;
    bool goingToEnd = true;
};

// Tile legend: 0 = floor, 1 = wall, 2 = stairs, 3 = elevator, 4 = extraction
const int floor1[rows][cols] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,2,0,1,0,0,1,1,0,0,1,1,0,0,1,0,3,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,0,1,1,1,0,0,0,0,0,0,1,1,1,0,1,1,1},
    {1,0,0,0,0,0,1,0,0,1,1,0,0,1,0,0,0,0,0,1},
    {1,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,1,0,1,1,1,1,0,1,0,0,1,0,1,1,1,1,0,1,1},
    {1,0,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
    {1,0,0,1,0,0,1,1,0,0,0,0,1,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,0,0,0,0,1,0,0,4,4,0,0,1,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

const int floor2[rows][cols] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,1,0,0,0,1,1,0,0,0,1,0,0,0,0,1},
    {1,0,2,0,0,1,0,0,0,0,0,0,0,0,1,0,0,3,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,1,0,1,1,1,1,0,1,1,1,1,0,1,1,1,1,0,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,0,1,1,0,0,0,0,1,1,0,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,0,1,1,1,1,0,1,1,0,1,0,1,0,1,0,1,1},
    {1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,0,0,1,0,0,1,0,0,1,0,0,1,0,0,1},
    {1,0,0,1,1,0,0,0,0,0,1,0,0,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

const int floor3[rows][cols] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,2,0,0,0,1,1,1,0,0,1,1,1,0,0,0,3,0,1},
    {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,0,1},
    {1,0,1,1,1,0,1,0,1,1,1,1,0,1,0,1,1,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,0,1,0,1,0,1,1,0,1,1,0,1,1,0,1,0,1,0,1},
    {1,0,1,0,1,0,0,0,0,0,0,0,0,0,0,1,0,1,0,1},
    {1,0,1,0,1,0,1,1,0,1,1,0,1,1,0,1,0,1,0,1},
    {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
    {1,1,1,0,1,1,1,0,1,1,1,1,0,1,1,1,0,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,0,0,1,1,1,0,0,1,1,1,0,0,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

const int floor4[rows][cols] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,0,2,0,1,1,1,0,0,0,0,0,0,1,1,1,0,3,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,0,1,1,1,0,1,1,0,1,1,1,0,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,1,0,0,0,0,0,0,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,1,0,0,0,0,0,0,1,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,0,1,1,1,0,1,1,0,0,1,1,0,1,1,1,0,1,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,0,1,0,0,0,0,0,1,0,0,1,0,0,0,0,0,1,0,1},
    {1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Function prototypes
int getTile(int currentFloor, int row, int col);
bool isWall(int currentFloor, float x, float y);
bool collidesWithWall(int currentFloor, float testX, float testY, float radius);
void initHostages(Hostage hostages[]);
void initGuards(Guard guards[]);
void movePlayer(Player& player, float dt);
void handleFloorChange(Player& player, Hostage hostages[], sf::Keyboard::Key key);
void rescueNearbyHostage(Player player, Hostage hostages[]);
void updateHostages(Hostage hostages[], Player player, float dt, bool& gameWon);
void updateGuards(Guard guards[], float dt);
bool checkGuardCaught(Guard guards[], Player player);
void updateWindowTitle(sf::RenderWindow& window, Player player, Hostage hostages[], bool gameWon, bool gameOver);
void drawFloor(sf::RenderWindow& window, int currentFloor);
void drawHostages(sf::RenderWindow& window, Hostage hostages[], int currentFloor);
void drawGuards(sf::RenderWindow& window, Guard guards[], int currentFloor);
void drawPlayer(sf::RenderWindow& window, Player player);

int main()
{
    Player player;
    player.floor = 0;
    player.pos = {9.5f * tileSize, 12.5f * tileSize};

    Hostage hostages[numHostages];
    Guard guards[numGuards];
    initHostages(hostages);
    initGuards(guards);
    bool gameWon = false;
    bool gameOver = false;

    sf::RenderWindow window(sf::VideoMode({800, 600}), "Hostage Rescue - Floor 1/4 | Rescued: 0/3");
    window.setFramerateLimit(60);
    sf::Clock clock;

    while (window.isOpen())
    {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;

        while (optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) window.close();
            else if (const sf::Event::KeyPressed* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->code == sf::Keyboard::Key::R)
                {
                    player.floor = 0;
                    player.pos = {9.5f * tileSize, 12.5f * tileSize};
                    gameWon = false;
                    gameOver = false;
                    initHostages(hostages);
                    initGuards(guards);
                }
                else if (!gameOver && !gameWon)
                {
                    if (keyPressed->code == sf::Keyboard::Key::F) rescueNearbyHostage(player, hostages);
                    else handleFloorChange(player, hostages, keyPressed->code);
                }
            }
        }

        if (!gameOver && !gameWon)
        {
            movePlayer(player, dt);
            updateHostages(hostages, player, dt, gameWon);
            updateGuards(guards, dt);
            if (checkGuardCaught(guards, player)) gameOver = true;
        }

        updateWindowTitle(window, player, hostages, gameWon, gameOver);

        window.clear(sf::Color::Black);
        drawFloor(window, player.floor);
        drawHostages(window, hostages, player.floor);
        drawGuards(window, guards, player.floor);
        drawPlayer(window, player);
        window.display();
    }

    return 0;
}

// Returns the tile type at (row, col) on the given floor, or 1 if out of bounds.
int getTile(int currentFloor, int row, int col)
{
    if (row < 0 || row >= rows || col < 0 || col >= cols) return 1;
    switch (currentFloor)
    {
        case 0: return floor1[row][col];
        case 1: return floor2[row][col];
        case 2: return floor3[row][col];
        case 3: return floor4[row][col];
        default: return 1;
    }
}

// Returns true if the pixel position (x, y) is inside a solid wall tile.
bool isWall(int currentFloor, float x, float y)
{
    int col = x / tileSize;
    int row = y / tileSize;
    return getTile(currentFloor, row, col) == 1;
}

// Returns true if any of the 4 bounding-box corners hits a wall.
bool collidesWithWall(int currentFloor, float testX, float testY, float radius)
{
    return isWall(currentFloor, testX - radius, testY - radius) ||
           isWall(currentFloor, testX + radius, testY - radius) ||
           isWall(currentFloor, testX - radius, testY + radius) ||
           isWall(currentFloor, testX + radius, testY + radius);
}

// Places the 3 hostages on open floor tiles across Floors 2, 3, and 4.
void initHostages(Hostage hostages[])
{
    hostages[0].floor = 1;
    hostages[0].pos = {17.5f * tileSize, 12.5f * tileSize}; // floor2[12][17] == 0
    hostages[0].state = 0;

    hostages[1].floor = 2;
    hostages[1].pos = {9.5f * tileSize, 7.5f * tileSize};   // floor3[7][9] == 0
    hostages[1].state = 0;

    hostages[2].floor = 3;
    hostages[2].pos = {10.5f * tileSize, 12.5f * tileSize}; // floor4[12][10] == 0
    hostages[2].state = 0;
}

// Places 3 patrolling guards on open hallways across Floors 2, 3, and 4.
void initGuards(Guard guards[])
{
    guards[0].floor = 1;
    guards[0].startPos = {5.5f * tileSize, 5.5f * tileSize};  // floor2[5][5..14] == 0
    guards[0].endPos = {14.5f * tileSize, 5.5f * tileSize};
    guards[0].pos = guards[0].startPos;
    guards[0].goingToEnd = true;

    guards[1].floor = 2;
    guards[1].startPos = {4.5f * tileSize, 11.5f * tileSize}; // floor3[11][4..15] == 0
    guards[1].endPos = {15.5f * tileSize, 11.5f * tileSize};
    guards[1].pos = guards[1].startPos;
    guards[1].goingToEnd = true;

    guards[2].floor = 3;
    guards[2].startPos = {3.5f * tileSize, 9.5f * tileSize};  // floor4[9][3..16] == 0
    guards[2].endPos = {16.5f * tileSize, 9.5f * tileSize};
    guards[2].pos = guards[2].startPos;
    guards[2].goingToEnd = true;
}

// Reads WASD/Arrow keys, normalizes diagonal movement, and slides along walls.
void movePlayer(Player& player, float dt)
{
    sf::Vector2f dir{0.0f, 0.0f};
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) dir.y -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) dir.y += 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) dir.x -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) dir.x += 1.0f;

    float length = sqrt(dir.x * dir.x + dir.y * dir.y);
    if (length > 0.0f) { dir.x /= length; dir.y /= length; }

    float nextX = player.pos.x + dir.x * player.speed * dt;
    if (!collidesWithWall(player.floor, nextX, player.pos.y, player.radius)) player.pos.x = nextX;

    float nextY = player.pos.y + dir.y * player.speed * dt;
    if (!collidesWithWall(player.floor, player.pos.x, nextY, player.radius)) player.pos.y = nextY;
}

// Switches floors via stairs/elevator and brings following hostages along.
void handleFloorChange(Player& player, Hostage hostages[], sf::Keyboard::Key key)
{
    int oldFloor = player.floor;
    int standingTile = getTile(player.floor, player.pos.y / tileSize, player.pos.x / tileSize);

    if (standingTile == 2)
    {
        if (key == sf::Keyboard::Key::E && player.floor < numFloors - 1) ++player.floor;
        else if (key == sf::Keyboard::Key::Q && player.floor > 0) --player.floor;
    }
    else if (standingTile == 3)
    {
        if (key == sf::Keyboard::Key::Num1) player.floor = 0;
        else if (key == sf::Keyboard::Key::Num2) player.floor = 1;
        else if (key == sf::Keyboard::Key::Num3) player.floor = 2;
        else if (key == sf::Keyboard::Key::Num4) player.floor = 3;
    }

    if (player.floor != oldFloor)
    {
        for (int i = 0; i < numHostages; ++i)
        {
            if (hostages[i].state == 1)
            {
                hostages[i].floor = player.floor;
                hostages[i].pos = player.pos;
            }
        }
    }
}

// Frees any trapped hostage on the same floor within 55 pixels when F is pressed.
void rescueNearbyHostage(Player player, Hostage hostages[])
{
    for (int i = 0; i < numHostages; ++i)
    {
        if (hostages[i].state == 0 && hostages[i].floor == player.floor)
        {
            float dx = player.pos.x - hostages[i].pos.x;
            float dy = player.pos.y - hostages[i].pos.y;
            if (sqrt(dx * dx + dy * dy) <= 55.0f) hostages[i].state = 1;
        }
    }
}

// Moves following hostages toward the player and extracts them on Floor 1 exit tiles.
void updateHostages(Hostage hostages[], Player player, float dt, bool& gameWon)
{
    int standingTile = getTile(player.floor, player.pos.y / tileSize, player.pos.x / tileSize);
    int rescuedCount = 0;

    for (int i = 0; i < numHostages; ++i)
    {
        if (hostages[i].state == 1 && player.floor == 0 && standingTile == 4) hostages[i].state = 2;

        if (hostages[i].state == 1 && hostages[i].floor == player.floor)
        {
            float dx = player.pos.x - hostages[i].pos.x;
            float dy = player.pos.y - hostages[i].pos.y;
            float dist = sqrt(dx * dx + dy * dy);
            if (dist > 32.0f)
            {
                float nextX = hostages[i].pos.x + (dx / dist) * hostages[i].speed * dt;
                if (!collidesWithWall(hostages[i].floor, nextX, hostages[i].pos.y, hostages[i].radius)) hostages[i].pos.x = nextX;

                float nextY = hostages[i].pos.y + (dy / dist) * hostages[i].speed * dt;
                if (!collidesWithWall(hostages[i].floor, hostages[i].pos.x, nextY, hostages[i].radius)) hostages[i].pos.y = nextY;
            }
        }

        if (hostages[i].state == 2) ++rescuedCount;
    }

    if (rescuedCount == numHostages) gameWon = true;
}

// Moves each guard back and forth between startPos and endPos.
void updateGuards(Guard guards[], float dt)
{
    for (int i = 0; i < numGuards; ++i)
    {
        sf::Vector2f target = guards[i].goingToEnd ? guards[i].endPos : guards[i].startPos;
        float dx = target.x - guards[i].pos.x;
        float dy = target.y - guards[i].pos.y;
        float dist = sqrt(dx * dx + dy * dy);

        if (dist <= 4.0f) guards[i].goingToEnd = !guards[i].goingToEnd;
        else
        {
            guards[i].pos.x += (dx / dist) * guards[i].speed * dt;
            guards[i].pos.y += (dy / dist) * guards[i].speed * dt;
        }
    }
}

// Returns true if any guard on the player's floor is within detectRadius of the player.
bool checkGuardCaught(Guard guards[], Player player)
{
    for (int i = 0; i < numGuards; ++i)
    {
        if (guards[i].floor == player.floor)
        {
            float dx = player.pos.x - guards[i].pos.x;
            float dy = player.pos.y - guards[i].pos.y;
            if (sqrt(dx * dx + dy * dy) <= guards[i].detectRadius) return true;
        }
    }
    return false;
}

// Updates the window title with floor, rescue count, and win/loss/transition hints.
void updateWindowTitle(sf::RenderWindow& window, Player player, Hostage hostages[], bool gameWon, bool gameOver)
{
    if (gameOver) { window.setTitle("CAUGHT BY GUARD! Press R to Restart"); return; }
    if (gameWon) { window.setTitle("MISSION COMPLETE! All 3 Hostages Rescued - Press R to Restart"); return; }

    int rescuedCount = 0;
    for (int i = 0; i < numHostages; ++i)
    {
        if (hostages[i].state == 2) ++rescuedCount;
    }

    int standingTile = getTile(player.floor, player.pos.y / tileSize, player.pos.x / tileSize);
    string title = "Hostage Rescue - Floor " + to_string(player.floor + 1) + "/" + to_string(numFloors) +
                   " | Rescued: " + to_string(rescuedCount) + "/" + to_string(numHostages);

    if (standingTile == 2) title += " | Stairs: [E] Up  [Q] Down";
    else if (standingTile == 3) title += " | Elevator: Press 1-4";

    window.setTitle(title);
}

// Draws all tiles for the given floor using distinct colors and a subtle grid outline.
void drawFloor(sf::RenderWindow& window, int currentFloor)
{
    sf::RectangleShape tile({tileSize, tileSize});
    tile.setOutlineThickness(-1.0f);
    tile.setOutlineColor(sf::Color(30, 34, 42));

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            int tileType = getTile(currentFloor, r, c);
            if (tileType == 0) tile.setFillColor(sf::Color(55, 62, 74));
            else if (tileType == 1) tile.setFillColor(sf::Color(20, 24, 31));
            else if (tileType == 2) tile.setFillColor(sf::Color(230, 175, 46));
            else if (tileType == 3) tile.setFillColor(sf::Color(56, 178, 224));
            else if (tileType == 4) tile.setFillColor(sf::Color(46, 204, 113));
            else tile.setFillColor(sf::Color::Magenta);

            tile.setPosition({c * tileSize, r * tileSize});
            window.draw(tile);
        }
    }
}

// Draws trapped (yellow) and following (cyan) hostages on the current floor.
void drawHostages(sf::RenderWindow& window, Hostage hostages[], int currentFloor)
{
    for (int i = 0; i < numHostages; ++i)
    {
        if (hostages[i].floor == currentFloor && hostages[i].state != 2)
        {
            sf::CircleShape shape(hostages[i].radius);
            shape.setOrigin({hostages[i].radius, hostages[i].radius});
            shape.setPosition(hostages[i].pos);
            shape.setFillColor(hostages[i].state == 0 ? sf::Color::Yellow : sf::Color::Cyan);
            shape.setOutlineThickness(2.0f);
            shape.setOutlineColor(sf::Color(15, 18, 24));
            window.draw(shape);
        }
    }
}

// Draws each guard on the current floor as a red circle with a translucent detection ring.
void drawGuards(sf::RenderWindow& window, Guard guards[], int currentFloor)
{
    for (int i = 0; i < numGuards; ++i)
    {
        if (guards[i].floor == currentFloor)
        {
            sf::CircleShape zone(guards[i].detectRadius);
            zone.setOrigin({guards[i].detectRadius, guards[i].detectRadius});
            zone.setPosition(guards[i].pos);
            zone.setFillColor(sf::Color(255, 0, 0, 50));
            window.draw(zone);

            sf::CircleShape body(guards[i].radius);
            body.setOrigin({guards[i].radius, guards[i].radius});
            body.setPosition(guards[i].pos);
            body.setFillColor(sf::Color::Red);
            body.setOutlineThickness(2.0f);
            body.setOutlineColor(sf::Color(15, 18, 24));
            window.draw(body);
        }
    }
}

// Draws the player as a bright circle with a dark outline centered on player.pos.
void drawPlayer(sf::RenderWindow& window, Player player)
{
    sf::CircleShape playerShape(player.radius);
    playerShape.setOrigin({player.radius, player.radius});
    playerShape.setPosition(player.pos);
    playerShape.setFillColor(sf::Color(245, 247, 250));
    playerShape.setOutlineThickness(2.0f);
    playerShape.setOutlineColor(sf::Color(15, 18, 24));
    window.draw(playerShape);
}
