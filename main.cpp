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

const int STATE_PATROL = 0;
const int STATE_CHASE = 1;
const int STATE_ATTACK = 2;

const int GAME_START = 0;
const int GAME_PLAYING = 1;
const int GAME_FAILED = 2;
const int GAME_COMPLETE = 3;

const unsigned int TARGET_FPS = 60;
const float MAX_FRAME_TIME = 0.05f;
const float FLOOR_SWITCH_COOLDOWN = 0.35f;

const int PLAYER_START_ROW = 12;
const int PLAYER_START_COL = 2;
const float PLAYER_RADIUS = 12.0f;
const float PLAYER_SPEED = 200.0f;
const int PLAYER_MAX_HEALTH = 5;
const float PLAYER_FIRE_COOLDOWN = 0.25f;

const float TAKEDOWN_COOLDOWN = 1.0f;
const float TAKEDOWN_RANGE = 1.2f * TILE_SIZE;
const float TAKEDOWN_BEHIND_DOT = -0.5f;

const float GUARD_RADIUS = 12.0f;
const int GUARD_MAX_HEALTH = 3;
const float GUARD_FLOOR1_HALL_SPEED = 75.0f;
const float GUARD_FLOOR1_UPPER_SPEED = 70.0f;
const float GUARD_FLOOR2_SPEED = 80.0f;
const float GUARD_FLOOR3_SPEED = 75.0f;
const float GUARD_CHASE_SPEED_MULTIPLIER = 1.65f;
const float GUARD_FIRST_SHOT_DELAY = 0.35f;
const float GUARD_FIRE_COOLDOWN = 1.0f;
const float VISION_RANGE = 5.0f * TILE_SIZE;
const float ATTACK_RANGE = 3.0f * TILE_SIZE;
const float VISION_HALF_COS = 0.70710678f;
const float VISION_HALF_ANGLE = 0.78539816f;
const float CHASE_GIVE_UP_TIME = 4.0f;

const float BULLET_SPEED = 520.0f;
const float GUARD_BULLET_SPEED = 400.0f;
const float BULLET_RADIUS = 4.0f;
const float NOISE_RADIUS = 6.0f * TILE_SIZE;
const float NOISE_DISPLAY_TIME = 0.5f;

const float HOSTAGE_RADIUS = 12.0f;
const float RESCUE_RANGE = 1.0f * TILE_SIZE;
const float RESCUE_TIME_REQUIRED = 2.0f;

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
    float takedownCooldown;
    int health;
    int maxHealth;
    int currentFloor;
};

struct Guard {
    float x;
    float y;
    float radius;
    int floor;
    std::vector<TilePoint> patrolPoints;
    int currentTarget;
    float patrolSpeed;
    float chaseSpeed;
    float facingX;
    float facingY;
    int health;
    int state;
    float lastKnownX;
    float lastKnownY;
    float searchTimer;
    float fireCooldown;
    bool alerted;
    bool alive;
};

struct Body {
    float x;
    float y;
    float radius;
    int floor;
    bool discovered;
};

struct Bullet {
    float x;
    float y;
    float dirX;
    float dirY;
    float speed;
    float radius;
    int floor;
    bool fromPlayer;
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

struct Hostage {
    float x;
    float y;
    float radius;
    int floor;
    bool freed;
};

struct RescueState {
    int hostageIndex;
    float timer;
};

float tileCenterX(int col) {
    return (col + 0.5f) * TILE_SIZE;
}

float tileCenterY(int row) {
    return (row + 0.5f) * TILE_SIZE;
}

void spawnBody(std::vector<Body>& bodies, const Guard& guard) {
    Body body;
    body.x = guard.x;
    body.y = guard.y;
    body.radius = guard.radius;
    body.floor = guard.floor;
    body.discovered = false;
    bodies.push_back(body);
}

Guard makeGuard(int floor, const std::vector<TilePoint>& patrolPoints, float patrolSpeed) {
    Guard guard;
    guard.floor = floor;
    guard.patrolPoints = patrolPoints;
    guard.radius = GUARD_RADIUS;
    guard.patrolSpeed = patrolSpeed;
    guard.chaseSpeed = patrolSpeed * GUARD_CHASE_SPEED_MULTIPLIER;
    guard.facingX = 1.0f;
    guard.facingY = 0.0f;
    guard.health = GUARD_MAX_HEALTH;
    guard.state = STATE_PATROL;
    guard.searchTimer = 0.0f;
    guard.fireCooldown = GUARD_FIRST_SHOT_DELAY;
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

    guard.lastKnownX = guard.x;
    guard.lastKnownY = guard.y;

    return guard;
}

void setupGuards(std::vector<Guard>& guards) {
    guards.clear();

    std::vector<TilePoint> floor1HallwayRoute;
    floor1HallwayRoute.push_back({6, 2});
    floor1HallwayRoute.push_back({6, 16});
    floor1HallwayRoute.push_back({8, 16});
    floor1HallwayRoute.push_back({8, 2});
    guards.push_back(makeGuard(0, floor1HallwayRoute, GUARD_FLOOR1_HALL_SPEED));

    std::vector<TilePoint> floor1UpperRoute;
    floor1UpperRoute.push_back({2, 8});
    floor1UpperRoute.push_back({2, 11});
    floor1UpperRoute.push_back({3, 11});
    floor1UpperRoute.push_back({3, 16});
    floor1UpperRoute.push_back({3, 8});
    guards.push_back(makeGuard(0, floor1UpperRoute, GUARD_FLOOR1_UPPER_SPEED));

    std::vector<TilePoint> floor2LoopRoute;
    floor2LoopRoute.push_back({2, 5});
    floor2LoopRoute.push_back({2, 13});
    floor2LoopRoute.push_back({9, 13});
    floor2LoopRoute.push_back({9, 5});
    guards.push_back(makeGuard(1, floor2LoopRoute, GUARD_FLOOR2_SPEED));

    std::vector<TilePoint> floor3CenterRoute;
    floor3CenterRoute.push_back({6, 6});
    floor3CenterRoute.push_back({6, 11});
    floor3CenterRoute.push_back({8, 11});
    floor3CenterRoute.push_back({8, 6});
    guards.push_back(makeGuard(2, floor3CenterRoute, GUARD_FLOOR3_SPEED));
}

Hostage makeHostage(int floorNumber, int tileRow, int tileCol) {
    Hostage hostage;
    hostage.x = tileCenterX(tileCol);
    hostage.y = tileCenterY(tileRow);
    hostage.radius = HOSTAGE_RADIUS;
    hostage.floor = floorNumber;
    hostage.freed = false;
    return hostage;
}

void setupHostages(std::vector<Hostage>& hostages) {
    hostages.clear();
    hostages.push_back(makeHostage(1, 6, 9));
    hostages.push_back(makeHostage(2, 7, 8));
}

int findNearbyUnfreedHostage(const Player& player, const std::vector<Hostage>& hostages) {
    for (std::size_t i = 0; i < hostages.size(); i++) {
        if (hostages[i].freed || hostages[i].floor != player.currentFloor) {
            continue;
        }

        float deltaX = player.x - hostages[i].x;
        float deltaY = player.y - hostages[i].y;
        float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);

        if (distance <= RESCUE_RANGE) {
            return static_cast<int>(i);
        }
    }

    return -1;
}

bool updateHostageRescue(
    const Player& player,
    std::vector<Hostage>& hostages,
    RescueState& rescueState,
    float deltaTime
) {
    int nearbyIndex = findNearbyUnfreedHostage(player, hostages);
    bool holdingRescueKey = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E);

    if (nearbyIndex == -1 || !holdingRescueKey) {
        rescueState.hostageIndex = -1;
        rescueState.timer = 0.0f;
        return false;
    }

    if (rescueState.hostageIndex != nearbyIndex) {
        rescueState.hostageIndex = nearbyIndex;
        rescueState.timer = 0.0f;
    }

    rescueState.timer += deltaTime;

    if (rescueState.timer >= RESCUE_TIME_REQUIRED) {
        hostages[nearbyIndex].freed = true;
        rescueState.hostageIndex = -1;
        rescueState.timer = 0.0f;
    }

    return true;
}

int countFreedHostages(const std::vector<Hostage>& hostages) {
    int freedCount = 0;
    for (std::size_t i = 0; i < hostages.size(); i++) {
        if (hostages[i].freed) {
            freedCount += 1;
        }
    }
    return freedCount;
}

bool allHostagesFreed(const std::vector<Hostage>& hostages) {
    if (hostages.empty()) {
        return false;
    }
    return countFreedHostages(hostages) == static_cast<int>(hostages.size());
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

bool hasLineOfSight(int (*floorGrid)[COLS], float x1, float y1, float x2, float y2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float distance = std::sqrt(dx * dx + dy * dy);
    if (distance < 1.0f) {
        return true;
    }

    float stepSize = 6.0f;
    int steps = static_cast<int>(distance / stepSize);
    float stepX = (dx / distance) * stepSize;
    float stepY = (dy / distance) * stepSize;

    float cx = x1;
    float cy = y1;
    for (int i = 1; i <= steps; i++) {
        cx += stepX;
        cy += stepY;
        int row = static_cast<int>(cy / TILE_SIZE);
        int col = static_cast<int>(cx / TILE_SIZE);
        if (isWallTile(floorGrid, row, col)) {
            return false;
        }
    }

    return true;
}

bool canGuardSeePoint(const Guard& guard, float targetX, float targetY, int (*floorGrid)[COLS]) {
    float dx = targetX - guard.x;
    float dy = targetY - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > VISION_RANGE) {
        return false;
    }

    if (distance > 1.0f) {
        float dirX = dx / distance;
        float dirY = dy / distance;
        float dot = guard.facingX * dirX + guard.facingY * dirY;
        if (dot < VISION_HALF_COS) {
            return false;
        }
    }

    return hasLineOfSight(floorGrid, guard.x, guard.y, targetX, targetY);
}

bool canGuardSeePlayer(const Guard& guard, const Player& player, int (*floorGrid)[COLS]) {
    if (guard.floor != player.currentFloor) {
        return false;
    }
    return canGuardSeePoint(guard, player.x, player.y, floorGrid);
}

bool canGuardSeeBody(const Guard& guard, const Body& body, int (*floorGrid)[COLS]) {
    if (guard.floor != body.floor) {
        return false;
    }
    return canGuardSeePoint(guard, body.x, body.y, floorGrid);
}

bool canTakedownGuard(const Player& player, const Guard& guard) {
    if (!guard.alive || guard.floor != player.currentFloor) {
        return false;
    }
    if (guard.state != STATE_PATROL || guard.alerted) {
        return false;
    }

    float dx = player.x - guard.x;
    float dy = player.y - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > TAKEDOWN_RANGE || distance < 0.001f) {
        return false;
    }

    float dirX = dx / distance;
    float dirY = dy / distance;
    float dot = guard.facingX * dirX + guard.facingY * dirY;

    return dot <= TAKEDOWN_BEHIND_DOT;
}

void handleSilentTakedown(
    Player& player,
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    float dt
) {
    if (player.takedownCooldown > 0.0f) {
        player.takedownCooldown -= dt;
        if (player.takedownCooldown < 0.0f) {
            player.takedownCooldown = 0.0f;
        }
    }

    if (player.takedownCooldown > 0.0f) {
        return;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
        for (std::size_t i = 0; i < guards.size(); i++) {
            Guard& guard = guards[i];
            if (canTakedownGuard(player, guard)) {
                guard.alive = false;
                spawnBody(bodies, guard);
                player.takedownCooldown = TAKEDOWN_COOLDOWN;
                return;
            }
        }
    }
}

int findNearestPatrolPoint(const Guard& guard) {
    if (guard.patrolPoints.empty()) {
        return 0;
    }

    int bestIndex = 0;
    float bestDistSq = -1.0f;

    for (std::size_t i = 0; i < guard.patrolPoints.size(); i++) {
        float px = tileCenterX(guard.patrolPoints[i].col);
        float py = tileCenterY(guard.patrolPoints[i].row);
        float dx = px - guard.x;
        float dy = py - guard.y;
        float distSq = dx * dx + dy * dy;

        if (bestDistSq < 0.0f || distSq < bestDistSq) {
            bestDistSq = distSq;
            bestIndex = static_cast<int>(i);
        }
    }

    return bestIndex;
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

void checkNoise(
    std::vector<Guard>& guards,
    float noiseX,
    float noiseY,
    float radius,
    int floor,
    int ignoreGuardIndex
) {
    for (std::size_t i = 0; i < guards.size(); i++) {
        if (static_cast<int>(i) == ignoreGuardIndex) {
            continue;
        }
        Guard& guard = guards[i];
        if (!guard.alive || guard.floor != floor) {
            continue;
        }

        float dx = guard.x - noiseX;
        float dy = guard.y - noiseY;
        float distance = std::sqrt(dx * dx + dy * dy);

        if (distance <= radius) {
            guard.alerted = true;
            guard.lastKnownX = noiseX;
            guard.lastKnownY = noiseY;
            guard.searchTimer = 0.0f;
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
        bullet.fromPlayer = true;
        bullets.push_back(bullet);

        NoiseRing ring;
        ring.x = player.x;
        ring.y = player.y;
        ring.radius = NOISE_RADIUS;
        ring.floor = player.currentFloor;
        ring.timeLeft = NOISE_DISPLAY_TIME;
        noiseRings.push_back(ring);

        checkNoise(guards, player.x, player.y, NOISE_RADIUS, player.currentFloor, -1);

        player.fireCooldown = PLAYER_FIRE_COOLDOWN;
    }
}

void updateBullets(
    std::vector<Bullet>& bullets,
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    Player& player,
    int (*floorGrid)[COLS],
    bool& gameOver,
    float dt
) {
    int currentFloorIndex = player.currentFloor;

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
        } else if (bullet.fromPlayer) {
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
                    guard.alerted = true;
                    guard.lastKnownX = player.x;
                    guard.lastKnownY = player.y;
                    guard.searchTimer = 0.0f;
                    if (guard.health <= 0) {
                        guard.alive = false;
                        spawnBody(bodies, guard);
                    }
                    removeBullet = true;
                    break;
                }
            }
        } else {
            float dx = bullet.x - player.x;
            float dy = bullet.y - player.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            if (distance <= bullet.radius + player.radius) {
                player.health -= 1;
                if (player.health <= 0) {
                    player.health = 0;
                    gameOver = true;
                }
                removeBullet = true;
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

void updateGuardState(
    Guard& guard,
    const Player& player,
    std::vector<Body>& bodies,
    int (*floorGrid)[COLS],
    float dt
) {
    bool seesPlayer = canGuardSeePlayer(guard, player, floorGrid);
    float dxToPlayer = player.x - guard.x;
    float dyToPlayer = player.y - guard.y;
    float distToPlayer = std::sqrt(dxToPlayer * dxToPlayer + dyToPlayer * dyToPlayer);

    if (seesPlayer) {
        guard.lastKnownX = player.x;
        guard.lastKnownY = player.y;
        guard.searchTimer = 0.0f;
    }

    if (guard.state == STATE_PATROL) {
        if (seesPlayer) {
            guard.state = STATE_CHASE;
            guard.searchTimer = 0.0f;
        } else if (guard.alerted) {
            guard.state = STATE_CHASE;
            guard.searchTimer = 0.0f;
        } else {
            for (std::size_t b = 0; b < bodies.size(); b++) {
                if (!bodies[b].discovered && canGuardSeeBody(guard, bodies[b], floorGrid)) {
                    bodies[b].discovered = true;
                    guard.alerted = true;
                    guard.lastKnownX = bodies[b].x;
                    guard.lastKnownY = bodies[b].y;
                    guard.searchTimer = 0.0f;
                    guard.state = STATE_CHASE;
                    break;
                }
            }
        }
    } else if (guard.state == STATE_CHASE) {
        if (seesPlayer && distToPlayer <= ATTACK_RANGE) {
            guard.state = STATE_ATTACK;
            guard.fireCooldown = GUARD_FIRST_SHOT_DELAY;
        } else if (!seesPlayer) {
            float dxTarget = guard.lastKnownX - guard.x;
            float dyTarget = guard.lastKnownY - guard.y;
            float distToTarget = std::sqrt(dxTarget * dxTarget + dyTarget * dyTarget);

            if (distToTarget <= 14.0f) {
                guard.searchTimer += dt;
                if (guard.searchTimer >= CHASE_GIVE_UP_TIME) {
                    guard.alerted = false;
                    guard.searchTimer = 0.0f;
                    guard.state = STATE_PATROL;
                    guard.currentTarget = findNearestPatrolPoint(guard);
                }
            }
        }
    } else if (guard.state == STATE_ATTACK) {
        if (!seesPlayer || distToPlayer > ATTACK_RANGE) {
            guard.state = STATE_CHASE;
        }
    }
}

void updatePatrol(Guard& guard, int (*floorGrid)[COLS], float dt) {
    if (guard.patrolPoints.empty()) {
        return;
    }

    TilePoint targetTile = guard.patrolPoints[guard.currentTarget];
    float targetX = tileCenterX(targetTile.col);
    float targetY = tileCenterY(targetTile.row);

    float dx = targetX - guard.x;
    float dy = targetY - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    float step = guard.patrolSpeed * dt;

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

void updateChase(Guard& guard, int (*floorGrid)[COLS], float dt) {
    float dx = guard.lastKnownX - guard.x;
    float dy = guard.lastKnownY - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance <= 8.0f) {
        return;
    }

    float dirX = dx / distance;
    float dirY = dy / distance;
    guard.facingX = dirX;
    guard.facingY = dirY;

    float step = guard.chaseSpeed * dt;
    float prevX = guard.x;
    float prevY = guard.y;

    float nextX = guard.x + dirX * step;
    if (!collidesWithWall(floorGrid, nextX, guard.y, guard.radius)) {
        guard.x = nextX;
    }

    float nextY = guard.y + dirY * step;
    if (!collidesWithWall(floorGrid, guard.x, nextY, guard.radius)) {
        guard.y = nextY;
    }

    float movedX = guard.x - prevX;
    float movedY = guard.y - prevY;
    if (movedX * movedX + movedY * movedY < 0.05f) {
        guard.searchTimer += dt;
        if (guard.searchTimer >= CHASE_GIVE_UP_TIME) {
            guard.alerted = false;
            guard.searchTimer = 0.0f;
            guard.state = STATE_PATROL;
            guard.currentTarget = findNearestPatrolPoint(guard);
        }
    }
}

void updateAttack(
    Guard& guard,
    int guardIndex,
    const Player& player,
    std::vector<Bullet>& bullets,
    std::vector<Guard>& guards,
    std::vector<NoiseRing>& noiseRings,
    float dt
) {
    float dx = player.x - guard.x;
    float dy = player.y - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > 1.0f) {
        guard.facingX = dx / distance;
        guard.facingY = dy / distance;
    }

    if (guard.fireCooldown > 0.0f) {
        guard.fireCooldown -= dt;
    }

    if (guard.fireCooldown <= 0.0f) {
        Bullet bullet;
        bullet.dirX = guard.facingX;
        bullet.dirY = guard.facingY;
        bullet.x = guard.x + bullet.dirX * (guard.radius + BULLET_RADIUS + 2.0f);
        bullet.y = guard.y + bullet.dirY * (guard.radius + BULLET_RADIUS + 2.0f);
        bullet.speed = GUARD_BULLET_SPEED;
        bullet.radius = BULLET_RADIUS;
        bullet.floor = guard.floor;
        bullet.fromPlayer = false;
        bullets.push_back(bullet);

        NoiseRing ring;
        ring.x = guard.x;
        ring.y = guard.y;
        ring.radius = NOISE_RADIUS;
        ring.floor = guard.floor;
        ring.timeLeft = NOISE_DISPLAY_TIME;
        noiseRings.push_back(ring);

        checkNoise(guards, guard.x, guard.y, NOISE_RADIUS, guard.floor, guardIndex);

        guard.fireCooldown = GUARD_FIRE_COOLDOWN;
    }
}

void updateGuards(
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    const Player& player,
    int (*floorGrid)[COLS],
    std::vector<Bullet>& bullets,
    std::vector<NoiseRing>& noiseRings,
    float dt
) {
    for (std::size_t i = 0; i < guards.size(); i++) {
        Guard& guard = guards[i];
        if (!guard.alive || guard.floor != player.currentFloor) {
            continue;
        }

        updateGuardState(guard, player, bodies, floorGrid, dt);

        if (guard.state == STATE_PATROL) {
            updatePatrol(guard, floorGrid, dt);
        } else if (guard.state == STATE_CHASE) {
            updateChase(guard, floorGrid, dt);
        } else if (guard.state == STATE_ATTACK) {
            updateAttack(guard, static_cast<int>(i), player, bullets, guards, noiseRings, dt);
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

void drawBodies(sf::RenderWindow& window, const std::vector<Body>& bodies, int currentFloorIndex) {
    for (std::size_t i = 0; i < bodies.size(); i++) {
        const Body& body = bodies[i];
        if (body.floor != currentFloorIndex) {
            continue;
        }

        sf::CircleShape shape(body.radius);
        shape.setOrigin({body.radius, body.radius});
        shape.setPosition({body.x, body.y});
        shape.setFillColor(sf::Color(115, 120, 128));
        shape.setOutlineThickness(1.5f);
        shape.setOutlineColor(sf::Color(65, 70, 78));
        window.draw(shape);
    }
}

void drawGuardVision(
    sf::RenderWindow& window,
    const std::vector<Guard>& guards,
    int currentFloorIndex,
    int (*floorGrid)[COLS]
) {
    const int rayCount = 16;

    for (std::size_t i = 0; i < guards.size(); i++) {
        const Guard& guard = guards[i];
        if (!guard.alive || guard.floor != currentFloorIndex) {
            continue;
        }

        float baseAngle = std::atan2(guard.facingY, guard.facingX);
        sf::VertexArray cone(sf::PrimitiveType::TriangleFan, rayCount + 2);

        sf::Color coneColor(255, 235, 120, 42);
        if (guard.state == STATE_CHASE) {
            coneColor = sf::Color(255, 155, 60, 52);
        } else if (guard.state == STATE_ATTACK) {
            coneColor = sf::Color(255, 65, 65, 65);
        }

        cone[0].position = {guard.x, guard.y};
        cone[0].color = coneColor;

        for (int r = 0; r <= rayCount; r++) {
            float fraction = static_cast<float>(r) / static_cast<float>(rayCount);
            float angle = baseAngle - VISION_HALF_ANGLE + fraction * (2.0f * VISION_HALF_ANGLE);
            float dirX = std::cos(angle);
            float dirY = std::sin(angle);

            float hitX = guard.x;
            float hitY = guard.y;
            float stepSize = 6.0f;

            for (float dist = stepSize; dist <= VISION_RANGE; dist += stepSize) {
                float testX = guard.x + dirX * dist;
                float testY = guard.y + dirY * dist;
                int row = static_cast<int>(testY / TILE_SIZE);
                int col = static_cast<int>(testX / TILE_SIZE);
                if (isWallTile(floorGrid, row, col)) {
                    break;
                }
                hitX = testX;
                hitY = testY;
            }

            cone[r + 1].position = {hitX, hitY};
            cone[r + 1].color = sf::Color(coneColor.r, coneColor.g, coneColor.b, 12);
        }

        window.draw(cone);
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
        if (bullet.fromPlayer) {
            shape.setFillColor(sf::Color(255, 235, 110));
        } else {
            shape.setFillColor(sf::Color(255, 95, 95));
        }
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

        if (guard.state == STATE_ATTACK) {
            body.setFillColor(sf::Color(255, 40, 40));
            body.setOutlineThickness(2.5f);
            body.setOutlineColor(sf::Color(255, 255, 255));
        } else if (guard.state == STATE_CHASE) {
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

void drawTakedownPrompts(
    sf::RenderWindow& window,
    const Player& player,
    const std::vector<Guard>& guards,
    const sf::Font* font
) {
    if (player.takedownCooldown > 0.0f) {
        return;
    }

    for (std::size_t i = 0; i < guards.size(); i++) {
        const Guard& guard = guards[i];
        if (!canTakedownGuard(player, guard)) {
            continue;
        }

        sf::RectangleShape badge({22.0f, 22.0f});
        badge.setOrigin({11.0f, 11.0f});
        badge.setPosition({guard.x, guard.y - guard.radius - 16.0f});
        badge.setFillColor(sf::Color(20, 26, 32, 235));
        badge.setOutlineThickness(1.5f);
        badge.setOutlineColor(sf::Color(90, 230, 140));
        window.draw(badge);

        if (font != nullptr) {
            sf::Text label(*font, "E", 14);
            label.setFillColor(sf::Color(235, 255, 240));
            label.setPosition({badge.getPosition().x - 5.0f, badge.getPosition().y - 9.0f});
            window.draw(label);
        }
    }
}

void drawHealthBar(sf::RenderWindow& window, const Player& player, const sf::Font* font) {
    float barWidth = 180.0f;
    float barHeight = 20.0f;
    float barX = 16.0f;
    float barY = 10.0f;

    sf::RectangleShape background({barWidth, barHeight});
    background.setPosition({barX, barY});
    background.setFillColor(sf::Color(20, 22, 28, 220));
    background.setOutlineThickness(2.0f);
    background.setOutlineColor(sf::Color(180, 190, 205));
    window.draw(background);

    float ratio = static_cast<float>(player.health) / static_cast<float>(player.maxHealth);
    if (ratio < 0.0f) {
        ratio = 0.0f;
    }

    sf::RectangleShape fill({barWidth * ratio, barHeight});
    fill.setPosition({barX, barY});
    if (player.health <= 1) {
        fill.setFillColor(sf::Color(225, 55, 55));
    } else if (player.health <= 2) {
        fill.setFillColor(sf::Color(235, 155, 45));
    } else {
        fill.setFillColor(sf::Color(60, 195, 110));
    }
    window.draw(fill);

    if (font != nullptr) {
        std::string hpText = "HP: " + std::to_string(player.health) + " / " + std::to_string(player.maxHealth);
        sf::Text label(*font, hpText, 14);
        label.setFillColor(sf::Color(245, 248, 250));
        label.setPosition({barX + barWidth + 12.0f, barY + 1.0f});
        window.draw(label);
    }
}

void drawStartScreen(sf::RenderWindow& window, const sf::Font* font) {
    sf::RectangleShape overlay({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    overlay.setFillColor(sf::Color(14, 18, 24, 235));
    window.draw(overlay);

    sf::RectangleShape panel({520.0f, 320.0f});
    panel.setPosition({(WINDOW_WIDTH - 520.0f) / 2.0f, (WINDOW_HEIGHT - 320.0f) / 2.0f});
    panel.setFillColor(sf::Color(24, 30, 38, 245));
    panel.setOutlineThickness(2.0f);
    panel.setOutlineColor(sf::Color(90, 200, 130));
    window.draw(panel);

    if (font == nullptr) {
        return;
    }

    float panelX = panel.getPosition().x;
    float panelY = panel.getPosition().y;

    sf::Text title(*font, "Hostage Rescue", 38);
    title.setFillColor(sf::Color(100, 230, 145));
    title.setPosition({panelX + 115.0f, panelY + 26.0f});
    window.draw(title);

    sf::Text controlsText(
        *font,
        "Controls:\n"
        "  WASD - Move\n"
        "  Space / Left Click - Shoot\n"
        "  E - Silent takedown or rescue hostage\n"
        "  E on stairs or elevator - Change floor",
        18
    );
    controlsText.setFillColor(sf::Color(230, 236, 242));
    controlsText.setPosition({panelX + 46.0f, panelY + 98.0f});
    window.draw(controlsText);

    sf::Text startPrompt(*font, "Press Enter to start", 22);
    startPrompt.setFillColor(sf::Color(245, 220, 95));
    startPrompt.setPosition({panelX + 156.0f, panelY + 258.0f});
    window.draw(startPrompt);
}

void drawMissionFailed(sf::RenderWindow& window, const sf::Font* font) {
    sf::RectangleShape overlay({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    overlay.setFillColor(sf::Color(10, 10, 14, 175));
    window.draw(overlay);

    sf::RectangleShape box({360.0f, 120.0f});
    box.setPosition({(WINDOW_WIDTH - 360.0f) / 2.0f, (WINDOW_HEIGHT - 120.0f) / 2.0f});
    box.setFillColor(sf::Color(28, 16, 18, 240));
    box.setOutlineThickness(3.0f);
    box.setOutlineColor(sf::Color(230, 55, 55));
    window.draw(box);

    if (font != nullptr) {
        sf::Text title(*font, "Mission Failed", 34);
        title.setFillColor(sf::Color(255, 85, 85));
        title.setPosition({box.getPosition().x + 68.0f, box.getPosition().y + 24.0f});
        window.draw(title);

        sf::Text subtitle(*font, "Press R to restart", 18);
        subtitle.setFillColor(sf::Color(225, 225, 230));
        subtitle.setPosition({box.getPosition().x + 104.0f, box.getPosition().y + 76.0f});
        window.draw(subtitle);
    }
}

void drawHostages(
    sf::RenderWindow& window,
    const std::vector<Hostage>& hostages,
    int currentFloorIndex
) {
    for (std::size_t i = 0; i < hostages.size(); i++) {
        const Hostage& hostage = hostages[i];
        if (hostage.floor != currentFloorIndex) {
            continue;
        }

        sf::CircleShape circle(hostage.radius);
        circle.setOrigin({hostage.radius, hostage.radius});
        circle.setPosition({hostage.x, hostage.y});

        if (hostage.freed) {
            circle.setFillColor(sf::Color(70, 210, 110));
        } else {
            circle.setFillColor(sf::Color(240, 210, 50));
        }

        window.draw(circle);
    }
}

void drawRescueBar(
    sf::RenderWindow& window,
    const std::vector<Hostage>& hostages,
    const RescueState& rescueState
) {
    if (rescueState.hostageIndex < 0 || rescueState.timer <= 0.0f) {
        return;
    }

    const Hostage& hostage = hostages[rescueState.hostageIndex];
    float barWidth = 38.0f;
    float barHeight = 7.0f;
    float barX = hostage.x - barWidth / 2.0f;
    float barY = hostage.y - hostage.radius - 14.0f;

    sf::RectangleShape background({barWidth, barHeight});
    background.setPosition({barX, barY});
    background.setFillColor(sf::Color(20, 24, 30, 230));
    background.setOutlineThickness(1.0f);
    background.setOutlineColor(sf::Color(220, 225, 235));
    window.draw(background);

    float progress = rescueState.timer / RESCUE_TIME_REQUIRED;
    if (progress > 1.0f) {
        progress = 1.0f;
    }

    sf::RectangleShape fill({barWidth * progress, barHeight});
    fill.setPosition({barX, barY});
    fill.setFillColor(sf::Color(240, 210, 50));
    window.draw(fill);
}

void drawHostageCounter(
    sf::RenderWindow& window,
    const std::vector<Hostage>& hostages,
    const sf::Font* font
) {
    if (font == nullptr) {
        return;
    }

    int freedCount = countFreedHostages(hostages);
    std::string counterText = "Hostages freed: " +
        std::to_string(freedCount) + " / " + std::to_string(hostages.size());

    sf::Text label(*font, counterText, 15);
    label.setFillColor(sf::Color(245, 235, 165));
    label.setPosition({290.0f, 11.0f});
    window.draw(label);
}

void drawMissionComplete(sf::RenderWindow& window, const sf::Font* font) {
    sf::RectangleShape overlay({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    overlay.setFillColor(sf::Color(10, 14, 12, 175));
    window.draw(overlay);

    sf::RectangleShape box({380.0f, 120.0f});
    box.setPosition({(WINDOW_WIDTH - 380.0f) / 2.0f, (WINDOW_HEIGHT - 120.0f) / 2.0f});
    box.setFillColor(sf::Color(16, 30, 22, 240));
    box.setOutlineThickness(3.0f);
    box.setOutlineColor(sf::Color(70, 210, 110));
    window.draw(box);

    if (font != nullptr) {
        sf::Text title(*font, "Mission Complete", 34);
        title.setFillColor(sf::Color(95, 235, 135));
        title.setPosition({box.getPosition().x + 56.0f, box.getPosition().y + 24.0f});
        window.draw(title);

        sf::Text subtitle(*font, "Press R to restart", 18);
        subtitle.setFillColor(sf::Color(225, 235, 228));
        subtitle.setPosition({box.getPosition().x + 114.0f, box.getPosition().y + 76.0f});
        window.draw(subtitle);
    }
}

void resetGame(
    Player& player,
    int floors[NUM_FLOORS][ROWS][COLS],
    int (*&currentFloor)[COLS],
    std::vector<Guard>& guards,
    std::vector<Hostage>& hostages,
    std::vector<Body>& bodies,
    std::vector<Bullet>& bullets,
    std::vector<NoiseRing>& noiseRings,
    RescueState& rescueState,
    FloorSwitchState& switchState,
    sf::RenderWindow& window
) {
    player.x = tileCenterX(PLAYER_START_COL);
    player.y = tileCenterY(PLAYER_START_ROW);
    player.radius = PLAYER_RADIUS;
    player.speed = PLAYER_SPEED;
    player.facingX = 1.0f;
    player.facingY = 0.0f;
    player.fireCooldown = 0.0f;
    player.takedownCooldown = 0.0f;
    player.maxHealth = PLAYER_MAX_HEALTH;
    player.health = PLAYER_MAX_HEALTH;
    player.currentFloor = 0;

    currentFloor = floors[player.currentFloor];

    setupGuards(guards);
    setupHostages(hostages);
    bodies.clear();
    bullets.clear();
    noiseRings.clear();

    rescueState.hostageIndex = -1;
    rescueState.timer = 0.0f;

    switchState.elevatorPromptOpen = false;
    switchState.stairsPromptOpen = false;
    switchState.cooldown = 0.0f;

    updateWindowTitle(window, player.currentFloor);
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
    window.setFramerateLimit(TARGET_FPS);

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
    int (*currentFloor)[COLS] = floors[0];
    std::vector<Guard> guards;
    std::vector<Hostage> hostages;
    std::vector<Body> bodies;
    std::vector<Bullet> bullets;
    std::vector<NoiseRing> noiseRings;
    RescueState rescueState;
    FloorSwitchState switchState;

    resetGame(
        player,
        floors,
        currentFloor,
        guards,
        hostages,
        bodies,
        bullets,
        noiseRings,
        rescueState,
        switchState,
        window
    );

    int gameState = GAME_START;

    sf::Clock clock;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        float deltaTime = clock.restart().asSeconds();
        if (deltaTime > MAX_FRAME_TIME) {
            deltaTime = MAX_FRAME_TIME;
        }

        if (gameState == GAME_START) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)) {
                gameState = GAME_PLAYING;
            }
        } else if (gameState == GAME_PLAYING) {
            handleFloorSwitching(player, floors, currentFloor, window, switchState, deltaTime);

            if (!switchState.elevatorPromptOpen && !switchState.stairsPromptOpen) {
                movePlayer(player, currentFloor, deltaTime);
                bool rescuingHostage = updateHostageRescue(player, hostages, rescueState, deltaTime);
                if (!rescuingHostage) {
                    handleSilentTakedown(player, guards, bodies, deltaTime);
                }
                handleShooting(player, bullets, guards, noiseRings, window, deltaTime);
            }

            bool playerDied = false;
            updateBullets(bullets, guards, bodies, player, currentFloor, playerDied, deltaTime);
            updateNoiseRings(noiseRings, deltaTime);
            updateGuards(guards, bodies, player, currentFloor, bullets, noiseRings, deltaTime);

            if (playerDied) {
                gameState = GAME_FAILED;
            } else if (allHostagesFreed(hostages)) {
                gameState = GAME_COMPLETE;
            }
        } else {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
                resetGame(
                    player,
                    floors,
                    currentFloor,
                    guards,
                    hostages,
                    bodies,
                    bullets,
                    noiseRings,
                    rescueState,
                    switchState,
                    window
                );
                gameState = GAME_PLAYING;
            }
        }

        window.clear(sf::Color(20, 22, 26));
        drawFloor(window, currentFloor);
        drawBodies(window, bodies, player.currentFloor);
        drawGuardVision(window, guards, player.currentFloor, currentFloor);
        drawNoiseRings(window, noiseRings, player.currentFloor);
        drawBullets(window, bullets, player.currentFloor);
        drawHostages(window, hostages, player.currentFloor);
        drawGuards(window, guards, player.currentFloor);
        drawPlayer(window, player);
        drawRescueBar(window, hostages, rescueState);
        drawTakedownPrompts(window, player, guards, fontPtr);
        drawHealthBar(window, player, fontPtr);
        drawHostageCounter(window, hostages, fontPtr);

        if (gameState == GAME_START) {
            drawStartScreen(window, fontPtr);
        } else if (gameState == GAME_FAILED) {
            drawMissionFailed(window, fontPtr);
        } else if (gameState == GAME_COMPLETE) {
            drawMissionComplete(window, fontPtr);
        } else {
            drawFloorPrompt(window, player, currentFloor, switchState, fontPtr);
        }
        window.display();
    }

    return 0;
}
