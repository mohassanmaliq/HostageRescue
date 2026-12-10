#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include <vector>

const int NUM_FLOORS = 4;
const int ROWS = 15;
const int COLS = 20;
const float TILE_SIZE = 40.0f;
const unsigned int WINDOW_WIDTH = COLS * 40;
const unsigned int WINDOW_HEIGHT = ROWS * 40;

const int TILE_FLOOR = 0;
const int TILE_WALL = 1;
const int TILE_STAIRS = 2;
const int TILE_ELEVATOR = 3;

const float FLOOR_SWITCH_COOLDOWN = 0.35f;
const float FIRE_COOLDOWN = 0.25f;
const float BULLET_SPEED = 520.0f;
const float BULLET_RADIUS = 4.0f;
const float NOISE_RADIUS = 6.0f * TILE_SIZE;
const float NOISE_DISPLAY_TIME = 0.5f;
const int GUARD_MAX_HEALTH = 3;

struct TilePoint {
    int row;
    int col;
};

struct Player {
    float x;
    float y;
    float radius;
    float speed;
    float facingX;
    float facingY;
    float fireCooldown;
    int health;
    int currentFloor;
};

struct Guard {
    float x;
    float y;
    float radius;
    int floor;
    std::vector<TilePoint> patrolPoints;
    int currentTarget;
    float speed;
    float facingX;
    float facingY;
    int health;
    bool alerted;
    bool alive;
};

struct Bullet {
    float x;
    float y;
    float dirX;
    float dirY;
    float speed;
    float radius;
    int floor;
};

struct NoiseRing {
    float x;
    float y;
    float radius;
    int floor;
    float timeLeft;
};

struct FloorSwitchState {
    bool elevatorPromptOpen;
    bool stairsPromptOpen;
    float cooldown;
};

float tileCenterX(int col) {
    return (col + 0.5f) * TILE_SIZE;
}

float tileCenterY(int row) {
    return (row + 0.5f) * TILE_SIZE;
}

Guard makeGuard(int floor, const std::vector<TilePoint>& patrolPoints, float speed) {
    Guard guard;
    guard.floor = floor;
    guard.patrolPoints = patrolPoints;
    guard.radius = 12.0f;
    guard.speed = speed;
    guard.facingX = 1.0f;
    guard.facingY = 0.0f;
    guard.health = GUARD_MAX_HEALTH;
    guard.alerted = false;
    guard.alive = true;

    if (!patrolPoints.empty()) {
        guard.x = tileCenterX(patrolPoints[0].col);
        guard.y = tileCenterY(patrolPoints[0].row);
        guard.currentTarget = patrolPoints.size() > 1 ? 1 : 0;
    } else {
        guard.x = tileCenterX(1);
        guard.y = tileCenterY(1);
        guard.currentTarget = 0;
    }

    return guard;
}

void setupGuards(std::vector<Guard>& guards) {
    guards.clear();

    std::vector<TilePoint> floor1HallwayRoute;
    floor1HallwayRoute.push_back({6, 2});
    floor1HallwayRoute.push_back({6, 16});
    floor1HallwayRoute.push_back({8, 16});
    floor1HallwayRoute.push_back({8, 2});
    guards.push_back(makeGuard(0, floor1HallwayRoute, 75.0f));

    std::vector<TilePoint> floor1UpperRoute;
    floor1UpperRoute.push_back({2, 8});
    floor1UpperRoute.push_back({2, 11});
    floor1UpperRoute.push_back({3, 11});
    floor1UpperRoute.push_back({3, 16});
    floor1UpperRoute.push_back({3, 8});
    guards.push_back(makeGuard(0, floor1UpperRoute, 70.0f));

    std::vector<TilePoint> floor2LoopRoute;
    floor2LoopRoute.push_back({2, 5});
    floor2LoopRoute.push_back({2, 13});
    floor2LoopRoute.push_back({9, 13});
    floor2LoopRoute.push_back({9, 5});
    guards.push_back(makeGuard(1, floor2LoopRoute, 80.0f));
}

int getTileAt(int (*floorGrid)[COLS], int row, int col) {
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) {
        return TILE_WALL;
    }
    return floorGrid[row][col];
}

bool isWallTile(int (*floorGrid)[COLS], int row, int col) {
    return getTileAt(floorGrid, row, col) == TILE_WALL;
}

bool collidesWithWall(int (*floorGrid)[COLS], float x, float y, float radius) {
    int leftCol = static_cast<int>((x - radius) / TILE_SIZE);
    int rightCol = static_cast<int>((x + radius) / TILE_SIZE);
    int topRow = static_cast<int>((y - radius) / TILE_SIZE);
    int bottomRow = static_cast<int>((y + radius) / TILE_SIZE);

    if (isWallTile(floorGrid, topRow, leftCol)) return true;
    if (isWallTile(floorGrid, topRow, rightCol)) return true;
    if (isWallTile(floorGrid, bottomRow, leftCol)) return true;
    if (isWallTile(floorGrid, bottomRow, rightCol)) return true;

    return false;
}

void updateWindowTitle(sf::RenderWindow& window, int currentFloor) {
    std::string title = "Hostage Rescue - Floor " + std::to_string(currentFloor + 1);
    window.setTitle(title);
}

void switchFloor(
    Player& player,
    int floors[NUM_FLOORS][ROWS][COLS],
    int (*&currentFloor)[COLS],
    sf::RenderWindow& window,
    FloorSwitchState& switchState,
    int targetFloor
) {
    if (targetFloor < 0 || targetFloor >= NUM_FLOORS) {
        return;
    }
    player.currentFloor = targetFloor;
    currentFloor = floors[player.currentFloor];
    switchState.elevatorPromptOpen = false;
    switchState.stairsPromptOpen = false;
    switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
    updateWindowTitle(window, player.currentFloor);
}

void handleFloorSwitching(
    Player& player,
    int floors[NUM_FLOORS][ROWS][COLS],
    int (*&currentFloor)[COLS],
    sf::RenderWindow& window,
    FloorSwitchState& switchState,
    float dt
) {
    if (switchState.cooldown > 0.0f) {
        switchState.cooldown -= dt;
        if (switchState.cooldown < 0.0f) {
            switchState.cooldown = 0.0f;
        }
    }

    if (switchState.elevatorPromptOpen) {
        if (switchState.cooldown <= 0.0f) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num1)) {
                switchFloor(player, floors, currentFloor, window, switchState, 0);
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num2)) {
                switchFloor(player, floors, currentFloor, window, switchState, 1);
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num3)) {
                switchFloor(player, floors, currentFloor, window, switchState, 2);
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Num4)) {
                switchFloor(player, floors, currentFloor, window, switchState, 3);
            } else if (
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)
            ) {
                switchState.elevatorPromptOpen = false;
                switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
            }
        }
        return;
    }

    if (switchState.stairsPromptOpen) {
        if (switchState.cooldown <= 0.0f) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                if (player.currentFloor < NUM_FLOORS - 1) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor + 1);
                } else {
                    switchState.stairsPromptOpen = false;
                    switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
                }
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                if (player.currentFloor > 0) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor - 1);
                } else {
                    switchState.stairsPromptOpen = false;
                    switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
                }
            } else if (
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)
            ) {
                switchState.stairsPromptOpen = false;
                switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
            }
        }
        return;
    }

    if (switchState.cooldown > 0.0f) {
        return;
    }

    int playerRow = static_cast<int>(player.y / TILE_SIZE);
    int playerCol = static_cast<int>(player.x / TILE_SIZE);
    int standingTile = getTileAt(currentFloor, playerRow, playerCol);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
        if (standingTile == TILE_STAIRS) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                if (player.currentFloor < NUM_FLOORS - 1) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor + 1);
                } else {
                    switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
                }
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                if (player.currentFloor > 0) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor - 1);
                } else {
                    switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
                }
            } else {
                switchState.stairsPromptOpen = true;
                switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
            }
        } else if (standingTile == TILE_ELEVATOR) {
            switchState.elevatorPromptOpen = true;
            switchState.cooldown = FLOOR_SWITCH_COOLDOWN;
        }
    }
}

void movePlayer(Player& player, int (*floorGrid)[COLS], float dt) {
    float dx = 0.0f;
    float dy = 0.0f;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        dy -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        dy += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
        dx -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
        dx += 1.0f;
    }

    if (dx != 0.0f || dy != 0.0f) {
        float length = std::sqrt(dx * dx + dy * dy);
        dx /= length;
        dy /= length;
        player.facingX = dx;
        player.facingY = dy;
    }

    float nextX = player.x + dx * player.speed * dt;
    if (!collidesWithWall(floorGrid, nextX, player.y, player.radius)) {
        player.x = nextX;
    }

    float nextY = player.y + dy * player.speed * dt;
    if (!collidesWithWall(floorGrid, player.x, nextY, player.radius)) {
        player.y = nextY;
    }
}

void checkNoise(std::vector<Guard>& guards, float noiseX, float noiseY, float radius, int floor) {
    for (std::size_t i = 0; i < guards.size(); i++) {
        Guard& guard = guards[i];
        if (!guard.alive || guard.floor != floor) {
            continue;
        }

        float dx = guard.x - noiseX;
        float dy = guard.y - noiseY;
        float distance = std::sqrt(dx * dx + dy * dy);

        if (distance <= radius) {
            guard.alerted = true;
        }
    }
}

void handleShooting(
    Player& player,
    std::vector<Bullet>& bullets,
    std::vector<Guard>& guards,
    std::vector<NoiseRing>& noiseRings,
    const sf::RenderWindow& window,
    float dt
) {
    if (player.fireCooldown > 0.0f) {
        player.fireCooldown -= dt;
        if (player.fireCooldown < 0.0f) {
            player.fireCooldown = 0.0f;
        }
    }

    if (player.fireCooldown > 0.0f || !window.hasFocus()) {
        return;
    }

    bool wantsToShoot =
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) ||
        sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

    if (wantsToShoot) {
        Bullet bullet;
        bullet.dirX = player.facingX;
        bullet.dirY = player.facingY;
        bullet.x = player.x + bullet.dirX * (player.radius + BULLET_RADIUS + 2.0f);
        bullet.y = player.y + bullet.dirY * (player.radius + BULLET_RADIUS + 2.0f);
        bullet.speed = BULLET_SPEED;
        bullet.radius = BULLET_RADIUS;
        bullet.floor = player.currentFloor;
        bullets.push_back(bullet);

        NoiseRing ring;
        ring.x = player.x;
        ring.y = player.y;
        ring.radius = NOISE_RADIUS;
        ring.floor = player.currentFloor;
        ring.timeLeft = NOISE_DISPLAY_TIME;
        noiseRings.push_back(ring);

        checkNoise(guards, player.x, player.y, NOISE_RADIUS, player.currentFloor);

        player.fireCooldown = FIRE_COOLDOWN;
    }
}

void updateBullets(
    std::vector<Bullet>& bullets,
    std::vector<Guard>& guards,
    int currentFloorIndex,
    int (*floorGrid)[COLS],
    float dt
) {
    for (int i = static_cast<int>(bullets.size()) - 1; i >= 0; i--) {
        Bullet& bullet = bullets[i];
        if (bullet.floor != currentFloorIndex) {
            continue;
        }

        bullet.x += bullet.dirX * bullet.speed * dt;
        bullet.y += bullet.dirY * bullet.speed * dt;

        bool removeBullet = false;

        if (
            bullet.x < 0.0f ||
            bullet.x > static_cast<float>(WINDOW_WIDTH) ||
            bullet.y < 0.0f ||
            bullet.y > static_cast<float>(WINDOW_HEIGHT)
        ) {
            removeBullet = true;
        } else if (collidesWithWall(floorGrid, bullet.x, bullet.y, bullet.radius)) {
            removeBullet = true;
        } else {
            for (std::size_t g = 0; g < guards.size(); g++) {
                Guard& guard = guards[g];
                if (!guard.alive || guard.floor != currentFloorIndex) {
                    continue;
                }

                float dx = bullet.x - guard.x;
                float dy = bullet.y - guard.y;
                float distance = std::sqrt(dx * dx + dy * dy);

                if (distance <= bullet.radius + guard.radius) {
                    guard.health -= 1;
                    if (guard.health <= 0) {
                        guard.alive = false;
                    }
                    removeBullet = true;
                    break;
                }
            }
        }

        if (removeBullet) {
            bullets.erase(bullets.begin() + i);
        }
    }
}

void updateNoiseRings(std::vector<NoiseRing>& noiseRings, float dt) {
    for (int i = static_cast<int>(noiseRings.size()) - 1; i >= 0; i--) {
        noiseRings[i].timeLeft -= dt;
        if (noiseRings[i].timeLeft <= 0.0f) {
            noiseRings.erase(noiseRings.begin() + i);
        }
    }
}

void updateGuards(std::vector<Guard>& guards, int currentFloorIndex, int (*floorGrid)[COLS], float dt) {
    for (std::size_t i = 0; i < guards.size(); i++) {
        Guard& guard = guards[i];
        if (!guard.alive || guard.floor != currentFloorIndex) {
            continue;
        }
        if (guard.patrolPoints.empty()) {
            continue;
        }

        TilePoint targetTile = guard.patrolPoints[guard.currentTarget];
        float targetX = tileCenterX(targetTile.col);
        float targetY = tileCenterY(targetTile.row);

        float dx = targetX - guard.x;
        float dy = targetY - guard.y;
        float distance = std::sqrt(dx * dx + dy * dy);
        float step = guard.speed * dt;

        if (distance <= step || distance < 1.0f) {
            if (!collidesWithWall(floorGrid, targetX, targetY, guard.radius)) {
                guard.x = targetX;
                guard.y = targetY;
            }
            guard.currentTarget = (guard.currentTarget + 1) % static_cast<int>(guard.patrolPoints.size());
        } else {
            float dirX = dx / distance;
            float dirY = dy / distance;
            guard.facingX = dirX;
            guard.facingY = dirY;

            float nextX = guard.x + dirX * step;
            if (!collidesWithWall(floorGrid, nextX, guard.y, guard.radius)) {
                guard.x = nextX;
            }

            float nextY = guard.y + dirY * step;
            if (!collidesWithWall(floorGrid, guard.x, nextY, guard.radius)) {
                guard.y = nextY;
            }
        }
    }
}

void drawFloor(sf::RenderWindow& window, int (*floorGrid)[COLS]) {
    sf::RectangleShape tile({TILE_SIZE, TILE_SIZE});
    tile.setOutlineThickness(-1.0f);
    tile.setOutlineColor(sf::Color(25, 28, 34));

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            tile.setPosition({c * TILE_SIZE, r * TILE_SIZE});

            if (floorGrid[r][c] == TILE_WALL) {
                tile.setFillColor(sf::Color(70, 78, 92));
            } else if (floorGrid[r][c] == TILE_STAIRS) {
                tile.setFillColor(sf::Color(180, 140, 50));
            } else if (floorGrid[r][c] == TILE_ELEVATOR) {
                tile.setFillColor(sf::Color(55, 145, 170));
            } else {
                tile.setFillColor(sf::Color(38, 42, 50));
            }

            window.draw(tile);
        }
    }
}

void drawNoiseRings(sf::RenderWindow& window, const std::vector<NoiseRing>& noiseRings, int currentFloorIndex) {
    for (std::size_t i = 0; i < noiseRings.size(); i++) {
        const NoiseRing& ring = noiseRings[i];
        if (ring.floor != currentFloorIndex) {
            continue;
        }

        float fade = ring.timeLeft / NOISE_DISPLAY_TIME;
        if (fade < 0.0f) {
            fade = 0.0f;
        }

        sf::CircleShape circle(ring.radius);
        circle.setOrigin({ring.radius, ring.radius});
        circle.setPosition({ring.x, ring.y});
        circle.setFillColor(sf::Color(255, 200, 80, static_cast<std::uint8_t>(28.0f * fade)));
        circle.setOutlineThickness(2.0f);
        circle.setOutlineColor(sf::Color(255, 210, 90, static_cast<std::uint8_t>(145.0f * fade)));
        window.draw(circle);
    }
}

void drawBullets(sf::RenderWindow& window, const std::vector<Bullet>& bullets, int currentFloorIndex) {
    for (std::size_t i = 0; i < bullets.size(); i++) {
        const Bullet& bullet = bullets[i];
        if (bullet.floor != currentFloorIndex) {
            continue;
        }

        sf::CircleShape shape(bullet.radius);
        shape.setOrigin({bullet.radius, bullet.radius});
        shape.setPosition({bullet.x, bullet.y});
        shape.setFillColor(sf::Color(255, 235, 110));
        window.draw(shape);
    }
}

void drawPlayer(sf::RenderWindow& window, const Player& player) {
    sf::CircleShape body(player.radius);
    body.setOrigin({player.radius, player.radius});
    body.setPosition({player.x, player.y});
    body.setFillColor(sf::Color(60, 190, 110));
    window.draw(body);

    sf::CircleShape indicator(4.0f);
    indicator.setOrigin({4.0f, 4.0f});
    indicator.setPosition({
        player.x + player.facingX * (player.radius - 2.0f),
        player.y + player.facingY * (player.radius - 2.0f)
    });
    indicator.setFillColor(sf::Color(235, 245, 235));
    window.draw(indicator);
}

void drawGuards(sf::RenderWindow& window, const std::vector<Guard>& guards, int currentFloorIndex) {
    for (std::size_t i = 0; i < guards.size(); i++) {
        const Guard& guard = guards[i];
        if (!guard.alive || guard.floor != currentFloorIndex) {
            continue;
        }

        sf::CircleShape body(guard.radius);
        body.setOrigin({guard.radius, guard.radius});
        body.setPosition({guard.x, guard.y});
        if (guard.alerted) {
            body.setFillColor(sf::Color(235, 135, 40));
        } else {
            body.setFillColor(sf::Color(210, 55, 55));
        }
        window.draw(body);

        sf::CircleShape indicator(4.0f);
        indicator.setOrigin({4.0f, 4.0f});
        indicator.setPosition({
            guard.x + guard.facingX * (guard.radius - 2.0f),
            guard.y + guard.facingY * (guard.radius - 2.0f)
        });
        indicator.setFillColor(sf::Color(245, 245, 245));
        window.draw(indicator);
    }
}

void drawFloorPrompt(
    sf::RenderWindow& window,
    const Player& player,
    int (*currentFloor)[COLS],
    const FloorSwitchState& switchState,
    const sf::Font* font
) {
    if (switchState.elevatorPromptOpen) {
        sf::RectangleShape panel({420.0f, 110.0f});
        panel.setPosition({(WINDOW_WIDTH - 420.0f) / 2.0f, WINDOW_HEIGHT - 140.0f});
        panel.setFillColor(sf::Color(18, 22, 28, 235));
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(sf::Color(55, 145, 170));
        window.draw(panel);

        if (font != nullptr) {
            sf::Text title(*font, "Elevator - Choose Floor (1-4)  |  Esc: Cancel", 16);
            title.setFillColor(sf::Color(235, 240, 245));
            title.setPosition({panel.getPosition().x + 20.0f, panel.getPosition().y + 14.0f});
            window.draw(title);
        }

        for (int i = 0; i < NUM_FLOORS; i++) {
            sf::RectangleShape button({76.0f, 42.0f});
            button.setPosition({panel.getPosition().x + 28.0f + i * 96.0f, panel.getPosition().y + 52.0f});
            if (i == player.currentFloor) {
                button.setFillColor(sf::Color(55, 145, 170));
            } else {
                button.setFillColor(sf::Color(45, 52, 64));
            }
            button.setOutlineThickness(1.0f);
            button.setOutlineColor(sf::Color(160, 175, 195));
            window.draw(button);

            if (font != nullptr) {
                sf::Text label(*font, "F" + std::to_string(i + 1), 18);
                label.setFillColor(sf::Color(245, 248, 252));
                label.setPosition({button.getPosition().x + 26.0f, button.getPosition().y + 9.0f});
                window.draw(label);
            }
        }
        return;
    }

    if (switchState.stairsPromptOpen) {
        sf::RectangleShape panel({440.0f, 64.0f});
        panel.setPosition({(WINDOW_WIDTH - 440.0f) / 2.0f, WINDOW_HEIGHT - 96.0f});
        panel.setFillColor(sf::Color(18, 22, 28, 235));
        panel.setOutlineThickness(2.0f);
        panel.setOutlineColor(sf::Color(180, 140, 50));
        window.draw(panel);

        if (font != nullptr) {
            std::string promptText = "Stairs (Floor " + std::to_string(player.currentFloor + 1) +
                ") - W: Up  |  S: Down  |  Esc: Cancel";
            sf::Text text(*font, promptText, 16);
            text.setFillColor(sf::Color(245, 238, 210));
            text.setPosition({panel.getPosition().x + 22.0f, panel.getPosition().y + 21.0f});
            window.draw(text);
        }
        return;
    }

    int playerRow = static_cast<int>(player.y / TILE_SIZE);
    int playerCol = static_cast<int>(player.x / TILE_SIZE);
    int standingTile = getTileAt(currentFloor, playerRow, playerCol);

    if (standingTile == TILE_STAIRS || standingTile == TILE_ELEVATOR) {
        sf::RectangleShape hintBox({340.0f, 36.0f});
        hintBox.setPosition({(WINDOW_WIDTH - 340.0f) / 2.0f, WINDOW_HEIGHT - 56.0f});
        hintBox.setFillColor(sf::Color(18, 22, 28, 210));
        hintBox.setOutlineThickness(1.0f);
        if (standingTile == TILE_STAIRS) {
            hintBox.setOutlineColor(sf::Color(180, 140, 50));
        } else {
            hintBox.setOutlineColor(sf::Color(55, 145, 170));
        }
        window.draw(hintBox);

        if (font != nullptr) {
            std::string hintText = standingTile == TILE_STAIRS
                ? "Stairs: Press E (W = Up, S = Down)"
                : "Elevator: Press E to choose floor";
            sf::Text hint(*font, hintText, 15);
            hint.setFillColor(sf::Color(235, 240, 245));
            hint.setPosition({hintBox.getPosition().x + 32.0f, hintBox.getPosition().y + 8.0f});
            window.draw(hint);
        }
    }
}

int main() {
    sf::RenderWindow window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Hostage Rescue - Floor 1");
    window.setFramerateLimit(60);

    sf::Font uiFont;
    const sf::Font* fontPtr = nullptr;
    if (uiFont.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        fontPtr = &uiFont;
    }

    int floors[NUM_FLOORS][ROWS][COLS] = {
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,2,1},
            {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
            {1,1,1,0,1,1,1,1,1,0,0,1,1,1,1,1,0,1,1,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,0,1,1,1,1,0,0,0,0,1,1,1,1,0,1,1,1},
            {1,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,1,0,0,0,0,1,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,2,1},
            {1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
            {1,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,1},
            {1,0,0,0,1,0,0,1,0,0,0,1,0,0,1,0,0,0,0,1},
            {1,0,0,0,1,0,0,1,0,0,0,0,0,0,1,0,1,1,1,1},
            {1,1,0,1,1,0,0,1,0,0,0,1,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,3,1},
            {1,0,0,0,0,0,0,1,1,0,1,1,0,0,1,0,0,0,0,1},
            {1,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1,1,0,1,1},
            {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,1,1,1,0,1,1,1,0,1,1,1,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,2,1},
            {1,0,1,1,0,0,1,1,0,1,0,0,1,1,0,0,0,0,0,1},
            {1,0,1,1,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,1,1,0,1,1,1,1,1,1,1,0,1,1,0,1,1,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,1,1,1,0,0,0,0,0,0,1,1,1,0,0,0,3,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,0,1,1,1,1,1,0,1,1,1,1,1,0,1,1,1,1,1},
            {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,1,1,0,0,1,0,1,0,1,1,0,0,1,1,0,0,1},
            {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1,1,0,0,1},
            {1,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,2,1},
            {1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1},
            {1,1,1,0,1,1,0,0,1,0,0,1,0,0,1,1,0,1,1,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,1},
            {1,0,1,1,1,0,0,0,1,0,0,1,0,0,0,1,1,0,3,1},
            {1,0,0,0,0,0,0,0,1,1,0,1,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,1,1,0,1,1,1,0,0,0,0,0,0,1,1,1,0,1,1,1},
            {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        }
    };

    Player player;
    player.x = 2.5f * TILE_SIZE;
    player.y = 12.5f * TILE_SIZE;
    player.radius = 12.0f;
    player.speed = 200.0f;
    player.facingX = 1.0f;
    player.facingY = 0.0f;
    player.fireCooldown = 0.0f;
    player.health = 100;
    player.currentFloor = 0;

    int (*currentFloor)[COLS] = floors[player.currentFloor];

    std::vector<Guard> guards;
    setupGuards(guards);

    std::vector<Bullet> bullets;
    std::vector<NoiseRing> noiseRings;

    FloorSwitchState switchState;
    switchState.elevatorPromptOpen = false;
    switchState.stairsPromptOpen = false;
    switchState.cooldown = 0.0f;

    updateWindowTitle(window, player.currentFloor);

    sf::Clock clock;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) {
            dt = 0.05f;
        }

        handleFloorSwitching(player, floors, currentFloor, window, switchState, dt);

        if (!switchState.elevatorPromptOpen && !switchState.stairsPromptOpen) {
            movePlayer(player, currentFloor, dt);
            handleShooting(player, bullets, guards, noiseRings, window, dt);
        }

        updateBullets(bullets, guards, player.currentFloor, currentFloor, dt);
        updateNoiseRings(noiseRings, dt);
        updateGuards(guards, player.currentFloor, currentFloor, dt);

        window.clear(sf::Color(20, 22, 26));
        drawFloor(window, currentFloor);
        drawNoiseRings(window, noiseRings, player.currentFloor);
        drawBullets(window, bullets, player.currentFloor);
        drawGuards(window, guards, player.currentFloor);
        drawPlayer(window, player);
        drawFloorPrompt(window, player, currentFloor, switchState, fontPtr);
        window.display();
    }

    return 0;
}
