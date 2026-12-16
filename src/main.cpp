#include <SFML/Graphics.hpp>
#include <optional>
#include <string>

constexpr int NUM_FLOORS = 4;
constexpr int ROWS = 15;
constexpr int COLS = 20;
constexpr float TILE_SIZE = 40.0f;

// Tile legend:
// 0 = walkable floor
// 1 = solid wall
// 2 = stairs   (aligned at [2][2] on all floors)
// 3 = elevator (aligned at [2][17] on all floors)
// 4 = extraction exit (Floor 0 only, near entrance)
const int building[NUM_FLOORS][ROWS][COLS] = {
    // Floor 0: Ground Lobby, Reception & Extraction Entrance
    {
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
    },

    // Floor 1: Office Cubicles & Conference Wing
    {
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
    },

    // Floor 2: Server Racks & Security Vault
    {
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
    },

    // Floor 3: Penthouse Command Suite & Holding Rooms
    {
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
    }
};

void drawFloor(sf::RenderWindow& window, int currentFloor)
{
    sf::RectangleShape tile({TILE_SIZE, TILE_SIZE});
    tile.setOutlineThickness(-1.0f);
    tile.setOutlineColor(sf::Color(30, 34, 42));

    for (int row = 0; row < ROWS; ++row)
    {
        for (int col = 0; col < COLS; ++col)
        {
            const int tileType = building[currentFloor][row][col];

            switch (tileType)
            {
                case 0: // Walkable floor
                    tile.setFillColor(sf::Color(55, 62, 74));
                    break;
                case 1: // Solid wall
                    tile.setFillColor(sf::Color(20, 24, 31));
                    break;
                case 2: // Stairs
                    tile.setFillColor(sf::Color(230, 175, 46));
                    break;
                case 3: // Elevator
                    tile.setFillColor(sf::Color(56, 178, 224));
                    break;
                case 4: // Extraction exit
                    tile.setFillColor(sf::Color(46, 204, 113));
                    break;
                default:
                    tile.setFillColor(sf::Color::Magenta);
                    break;
            }

            tile.setPosition({static_cast<float>(col) * TILE_SIZE,
                              static_cast<float>(row) * TILE_SIZE});
            window.draw(tile);
        }
    }
}

int main()
{
    int currentFloor = 0;

    sf::RenderWindow window(
        sf::VideoMode({static_cast<unsigned int>(COLS * TILE_SIZE),
                       static_cast<unsigned int>(ROWS * TILE_SIZE)}),
        "Hostage Rescue - Floor 1 / 4");
    window.setFramerateLimit(60);

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                int nextFloor = currentFloor;
                switch (keyPressed->code)
                {
                    case sf::Keyboard::Key::Num1: nextFloor = 0; break;
                    case sf::Keyboard::Key::Num2: nextFloor = 1; break;
                    case sf::Keyboard::Key::Num3: nextFloor = 2; break;
                    case sf::Keyboard::Key::Num4: nextFloor = 3; break;
                    default: break;
                }

                if (nextFloor != currentFloor)
                {
                    currentFloor = nextFloor;
                    window.setTitle(
                        "Hostage Rescue - Floor " +
                        std::to_string(currentFloor + 1) +
                        " / " +
                        std::to_string(NUM_FLOORS));
                }
            }
        }

        window.clear(sf::Color::Black);
        drawFloor(window, currentFloor);
        window.display();
    }

    return 0;
}
