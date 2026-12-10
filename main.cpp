#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include <vector>

const int numFloors = 4;
const int gridRows = 15;
const int gridCols = 20;
const float tileSize = 40.0f;
const unsigned int windowWidth = gridCols * 40;
const unsigned int windowHeight = gridRows * 40;

const int tileFloor = 0;
const int tileWall = 1;
const int tileStairs = 2;
const int tileElevator = 3;

const int statePatrol = 0;
const int stateChase = 1;
const int stateAttack = 2;

const int gameStart = 0;
const int gamePlaying = 1;
const int gameFailed = 2;
const int gameComplete = 3;

const unsigned int targetFps = 60;
const float maxFrameTime = 0.05f;
const float switchCooldown = 0.35f;

const int playerStartRow = 12;
const int playerStartCol = 2;
const float playerRadius = 12.0f;
const float playerSpeed = 200.0f;
const int playerMaxHealth = 5;
const float playerFireDelay = 0.25f;

const float takedownDelay = 1.0f;
const float takedownRange = 1.2f * tileSize;
const float takedownBehindDot = -0.5f;

const float guardRadius = 12.0f;
const int guardMaxHealth = 3;
const float hallGuardSpeed = 75.0f;
const float upperGuardSpeed = 70.0f;
const float floor2GuardSpeed = 80.0f;
const float floor3GuardSpeed = 75.0f;
const float chaseSpeedScale = 1.65f;
const float guardFirstShotDelay = 0.35f;
const float guardFireDelay = 1.0f;
const float visionRange = 5.0f * tileSize;
const float attackRange = 3.0f * tileSize;
const float visionHalfCos = 0.70710678f;
const float visionHalfAngle = 0.78539816f;
const float chaseGiveUpTime = 4.0f;

const float bulletSpeed = 520.0f;
const float guardBulletSpeed = 400.0f;
const float bulletRadius = 4.0f;
const float noiseRadius = 6.0f * tileSize;
const float noiseShowTime = 0.5f;

const float hostageRadius = 12.0f;
const float rescueRange = 1.0f * tileSize;
const float rescueTime = 2.0f;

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
    float fireTimer;
    float takedownTimer;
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
    int patrolIndex;
    float patrolSpeed;
    float chaseSpeed;
    float facingX;
    float facingY;
    int health;
    int state;
    float lastKnownX;
    float lastKnownY;
    float searchTimer;
    float fireTimer;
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
    bool elevatorOpen;
    bool stairsOpen;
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
    return (col + 0.5f) * tileSize;
}

float tileCenterY(int row) {
    return (row + 0.5f) * tileSize;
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
    guard.radius = guardRadius;
    guard.patrolSpeed = patrolSpeed;
    guard.chaseSpeed = patrolSpeed * chaseSpeedScale;
    guard.facingX = 1.0f;
    guard.facingY = 0.0f;
    guard.health = guardMaxHealth;
    guard.state = statePatrol;
    guard.searchTimer = 0.0f;
    guard.fireTimer = guardFirstShotDelay;
    guard.alerted = false;
    guard.alive = true;

    if (!patrolPoints.empty()) {
        guard.x = tileCenterX(patrolPoints[0].col);
        guard.y = tileCenterY(patrolPoints[0].row);
        guard.patrolIndex = patrolPoints.size() > 1 ? 1 : 0;
    } else {
        guard.x = tileCenterX(1);
        guard.y = tileCenterY(1);
        guard.patrolIndex = 0;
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
    guards.push_back(makeGuard(0, floor1HallwayRoute, hallGuardSpeed));

    std::vector<TilePoint> floor1UpperRoute;
    floor1UpperRoute.push_back({2, 8});
    floor1UpperRoute.push_back({2, 11});
    floor1UpperRoute.push_back({3, 11});
    floor1UpperRoute.push_back({3, 16});
    floor1UpperRoute.push_back({3, 8});
    guards.push_back(makeGuard(0, floor1UpperRoute, upperGuardSpeed));

    std::vector<TilePoint> floor2LoopRoute;
    floor2LoopRoute.push_back({2, 5});
    floor2LoopRoute.push_back({2, 13});
    floor2LoopRoute.push_back({9, 13});
    floor2LoopRoute.push_back({9, 5});
    guards.push_back(makeGuard(1, floor2LoopRoute, floor2GuardSpeed));

    std::vector<TilePoint> floor3CenterRoute;
    floor3CenterRoute.push_back({6, 6});
    floor3CenterRoute.push_back({6, 11});
    floor3CenterRoute.push_back({8, 11});
    floor3CenterRoute.push_back({8, 6});
    guards.push_back(makeGuard(2, floor3CenterRoute, floor3GuardSpeed));
}

Hostage makeHostage(int floorNumber, int tileRow, int tileCol) {
    Hostage hostage;
    hostage.x = tileCenterX(tileCol);
    hostage.y = tileCenterY(tileRow);
    hostage.radius = hostageRadius;
    hostage.floor = floorNumber;
    hostage.freed = false;
    return hostage;
}

void setupHostages(std::vector<Hostage>& hostages) {
    hostages.clear();
    hostages.push_back(makeHostage(1, 6, 9));
    hostages.push_back(makeHostage(2, 7, 8));
}

int findNearbyHostage(const Player& player, const std::vector<Hostage>& hostages) {
    for (std::size_t i = 0; i < hostages.size(); i++) {
        if (hostages[i].freed || hostages[i].floor != player.currentFloor) {
            continue;
        }

        float deltaX = player.x - hostages[i].x;
        float deltaY = player.y - hostages[i].y;
        float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);

        if (distance <= rescueRange) {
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
    int nearbyIndex = findNearbyHostage(player, hostages);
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

    if (rescueState.timer >= rescueTime) {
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

int getTileAt(int (*floorGrid)[gridCols], int row, int col) {
    if (row < 0 || row >= gridRows || col < 0 || col >= gridCols) {
        return tileWall;
    }
    return floorGrid[row][col];
}

bool isWallTile(int (*floorGrid)[gridCols], int row, int col) {
    return getTileAt(floorGrid, row, col) == tileWall;
}

bool collidesWithWall(int (*floorGrid)[gridCols], float x, float y, float radius) {
    int leftCol = static_cast<int>((x - radius) / tileSize);
    int rightCol = static_cast<int>((x + radius) / tileSize);
    int topRow = static_cast<int>((y - radius) / tileSize);
    int bottomRow = static_cast<int>((y + radius) / tileSize);

    if (isWallTile(floorGrid, topRow, leftCol)) return true;
    if (isWallTile(floorGrid, topRow, rightCol)) return true;
    if (isWallTile(floorGrid, bottomRow, leftCol)) return true;
    if (isWallTile(floorGrid, bottomRow, rightCol)) return true;

    return false;
}

bool hasLineOfSight(int (*floorGrid)[gridCols], float x1, float y1, float x2, float y2) {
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
        int row = static_cast<int>(cy / tileSize);
        int col = static_cast<int>(cx / tileSize);
        if (isWallTile(floorGrid, row, col)) {
            return false;
        }
    }

    return true;
}

bool canGuardSeePoint(const Guard& guard, float targetX, float targetY, int (*floorGrid)[gridCols]) {
    float dx = targetX - guard.x;
    float dy = targetY - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > visionRange) {
        return false;
    }

    if (distance > 1.0f) {
        float dirX = dx / distance;
        float dirY = dy / distance;
        float dot = guard.facingX * dirX + guard.facingY * dirY;
        if (dot < visionHalfCos) {
            return false;
        }
    }

    return hasLineOfSight(floorGrid, guard.x, guard.y, targetX, targetY);
}

bool canGuardSeePlayer(const Guard& guard, const Player& player, int (*floorGrid)[gridCols]) {
    if (guard.floor != player.currentFloor) {
        return false;
    }
    return canGuardSeePoint(guard, player.x, player.y, floorGrid);
}

bool canGuardSeeBody(const Guard& guard, const Body& body, int (*floorGrid)[gridCols]) {
    if (guard.floor != body.floor) {
        return false;
    }
    return canGuardSeePoint(guard, body.x, body.y, floorGrid);
}

bool canTakedownGuard(const Player& player, const Guard& guard) {
    if (!guard.alive || guard.floor != player.currentFloor) {
        return false;
    }
    if (guard.state != statePatrol || guard.alerted) {
        return false;
    }

    float dx = player.x - guard.x;
    float dy = player.y - guard.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance > takedownRange || distance < 0.001f) {
        return false;
    }

    float dirX = dx / distance;
    float dirY = dy / distance;
    float dot = guard.facingX * dirX + guard.facingY * dirY;

    return dot <= takedownBehindDot;
}

void handleSilentTakedown(
    Player& player,
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    float dt
) {
    if (player.takedownTimer > 0.0f) {
        player.takedownTimer -= dt;
        if (player.takedownTimer < 0.0f) {
            player.takedownTimer = 0.0f;
        }
    }

    if (player.takedownTimer > 0.0f) {
        return;
    }

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
        for (std::size_t i = 0; i < guards.size(); i++) {
            Guard& guard = guards[i];
            if (canTakedownGuard(player, guard)) {
                guard.alive = false;
                spawnBody(bodies, guard);
                player.takedownTimer = takedownDelay;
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
    int floors[numFloors][gridRows][gridCols],
    int (*&currentFloor)[gridCols],
    sf::RenderWindow& window,
    FloorSwitchState& switchState,
    int targetFloor
) {
    if (targetFloor < 0 || targetFloor >= numFloors) {
        return;
    }
    player.currentFloor = targetFloor;
    currentFloor = floors[player.currentFloor];
    switchState.elevatorOpen = false;
    switchState.stairsOpen = false;
    switchState.cooldown = switchCooldown;
    updateWindowTitle(window, player.currentFloor);
}

void handleFloorSwitching(
    Player& player,
    int floors[numFloors][gridRows][gridCols],
    int (*&currentFloor)[gridCols],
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

    if (switchState.elevatorOpen) {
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
                switchState.elevatorOpen = false;
                switchState.cooldown = switchCooldown;
            }
        }
        return;
    }

    if (switchState.stairsOpen) {
        if (switchState.cooldown <= 0.0f) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                if (player.currentFloor < numFloors - 1) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor + 1);
                } else {
                    switchState.stairsOpen = false;
                    switchState.cooldown = switchCooldown;
                }
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                if (player.currentFloor > 0) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor - 1);
                } else {
                    switchState.stairsOpen = false;
                    switchState.cooldown = switchCooldown;
                }
            } else if (
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)
            ) {
                switchState.stairsOpen = false;
                switchState.cooldown = switchCooldown;
            }
        }
        return;
    }

    if (switchState.cooldown > 0.0f) {
        return;
    }

    int playerRow = static_cast<int>(player.y / tileSize);
    int playerCol = static_cast<int>(player.x / tileSize);
    int standingTile = getTileAt(currentFloor, playerRow, playerCol);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
        if (standingTile == tileStairs) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
                if (player.currentFloor < numFloors - 1) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor + 1);
                } else {
                    switchState.cooldown = switchCooldown;
                }
            } else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
                if (player.currentFloor > 0) {
                    switchFloor(player, floors, currentFloor, window, switchState, player.currentFloor - 1);
                } else {
                    switchState.cooldown = switchCooldown;
                }
            } else {
                switchState.stairsOpen = true;
                switchState.cooldown = switchCooldown;
            }
        } else if (standingTile == tileElevator) {
            switchState.elevatorOpen = true;
            switchState.cooldown = switchCooldown;
        }
    }
}

void movePlayer(Player& player, int (*floorGrid)[gridCols], float dt) {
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
    if (player.fireTimer > 0.0f) {
        player.fireTimer -= dt;
        if (player.fireTimer < 0.0f) {
            player.fireTimer = 0.0f;
        }
    }

    if (player.fireTimer > 0.0f || !window.hasFocus()) {
        return;
    }

    bool wantsToShoot =
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) ||
        sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

    if (wantsToShoot) {
        Bullet bullet;
        bullet.dirX = player.facingX;
        bullet.dirY = player.facingY;
        bullet.x = player.x + bullet.dirX * (player.radius + bulletRadius + 2.0f);
        bullet.y = player.y + bullet.dirY * (player.radius + bulletRadius + 2.0f);
        bullet.speed = bulletSpeed;
        bullet.radius = bulletRadius;
        bullet.floor = player.currentFloor;
        bullet.fromPlayer = true;
        bullets.push_back(bullet);

        NoiseRing ring;
        ring.x = player.x;
        ring.y = player.y;
        ring.radius = noiseRadius;
        ring.floor = player.currentFloor;
        ring.timeLeft = noiseShowTime;
        noiseRings.push_back(ring);

        checkNoise(guards, player.x, player.y, noiseRadius, player.currentFloor, -1);

        player.fireTimer = playerFireDelay;
    }
}

void updateBullets(
    std::vector<Bullet>& bullets,
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    Player& player,
    int (*floorGrid)[gridCols],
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
            bullet.x > static_cast<float>(windowWidth) ||
            bullet.y < 0.0f ||
            bullet.y > static_cast<float>(windowHeight)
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
    int (*floorGrid)[gridCols],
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

    if (guard.state == statePatrol) {
        if (seesPlayer) {
            guard.state = stateChase;
            guard.searchTimer = 0.0f;
        } else if (guard.alerted) {
            guard.state = stateChase;
            guard.searchTimer = 0.0f;
        } else {
            for (std::size_t b = 0; b < bodies.size(); b++) {
                if (!bodies[b].discovered && canGuardSeeBody(guard, bodies[b], floorGrid)) {
                    bodies[b].discovered = true;
                    guard.alerted = true;
                    guard.lastKnownX = bodies[b].x;
                    guard.lastKnownY = bodies[b].y;
                    guard.searchTimer = 0.0f;
                    guard.state = stateChase;
                    break;
                }
            }
        }
    } else if (guard.state == stateChase) {
        if (seesPlayer && distToPlayer <= attackRange) {
            guard.state = stateAttack;
            guard.fireTimer = guardFirstShotDelay;
        } else if (!seesPlayer) {
            float dxTarget = guard.lastKnownX - guard.x;
            float dyTarget = guard.lastKnownY - guard.y;
            float distToTarget = std::sqrt(dxTarget * dxTarget + dyTarget * dyTarget);

            if (distToTarget <= 14.0f) {
                guard.searchTimer += dt;
                if (guard.searchTimer >= chaseGiveUpTime) {
                    guard.alerted = false;
                    guard.searchTimer = 0.0f;
                    guard.state = statePatrol;
                    guard.patrolIndex = findNearestPatrolPoint(guard);
                }
            }
        }
    } else if (guard.state == stateAttack) {
        if (!seesPlayer || distToPlayer > attackRange) {
            guard.state = stateChase;
        }
    }
}

void updatePatrol(Guard& guard, int (*floorGrid)[gridCols], float dt) {
    if (guard.patrolPoints.empty()) {
        return;
    }

    TilePoint targetTile = guard.patrolPoints[guard.patrolIndex];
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
        guard.patrolIndex = (guard.patrolIndex + 1) % static_cast<int>(guard.patrolPoints.size());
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

void updateChase(Guard& guard, int (*floorGrid)[gridCols], float dt) {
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
        if (guard.searchTimer >= chaseGiveUpTime) {
            guard.alerted = false;
            guard.searchTimer = 0.0f;
            guard.state = statePatrol;
            guard.patrolIndex = findNearestPatrolPoint(guard);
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

    if (guard.fireTimer > 0.0f) {
        guard.fireTimer -= dt;
    }

    if (guard.fireTimer <= 0.0f) {
        Bullet bullet;
        bullet.dirX = guard.facingX;
        bullet.dirY = guard.facingY;
        bullet.x = guard.x + bullet.dirX * (guard.radius + bulletRadius + 2.0f);
        bullet.y = guard.y + bullet.dirY * (guard.radius + bulletRadius + 2.0f);
        bullet.speed = guardBulletSpeed;
        bullet.radius = bulletRadius;
        bullet.floor = guard.floor;
        bullet.fromPlayer = false;
        bullets.push_back(bullet);

        NoiseRing ring;
        ring.x = guard.x;
        ring.y = guard.y;
        ring.radius = noiseRadius;
        ring.floor = guard.floor;
        ring.timeLeft = noiseShowTime;
        noiseRings.push_back(ring);

        checkNoise(guards, guard.x, guard.y, noiseRadius, guard.floor, guardIndex);

        guard.fireTimer = guardFireDelay;
    }
}

void updateGuards(
    std::vector<Guard>& guards,
    std::vector<Body>& bodies,
    const Player& player,
    int (*floorGrid)[gridCols],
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

        if (guard.state == statePatrol) {
            updatePatrol(guard, floorGrid, dt);
        } else if (guard.state == stateChase) {
            updateChase(guard, floorGrid, dt);
        } else if (guard.state == stateAttack) {
            updateAttack(guard, static_cast<int>(i), player, bullets, guards, noiseRings, dt);
        }
    }
}

void drawFloor(sf::RenderWindow& window, int (*floorGrid)[gridCols]) {
    sf::RectangleShape tile({tileSize, tileSize});
    tile.setOutlineThickness(-1.0f);
    tile.setOutlineColor(sf::Color(25, 28, 34));

    for (int r = 0; r < gridRows; r++) {
        for (int c = 0; c < gridCols; c++) {
            tile.setPosition({c * tileSize, r * tileSize});

            if (floorGrid[r][c] == tileWall) {
                tile.setFillColor(sf::Color(70, 78, 92));
            } else if (floorGrid[r][c] == tileStairs) {
                tile.setFillColor(sf::Color(180, 140, 50));
            } else if (floorGrid[r][c] == tileElevator) {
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
    int (*floorGrid)[gridCols]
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
        if (guard.state == stateChase) {
            coneColor = sf::Color(255, 155, 60, 52);
        } else if (guard.state == stateAttack) {
            coneColor = sf::Color(255, 65, 65, 65);
        }

        cone[0].position = {guard.x, guard.y};
        cone[0].color = coneColor;

        for (int r = 0; r <= rayCount; r++) {
            float fraction = static_cast<float>(r) / static_cast<float>(rayCount);
            float angle = baseAngle - visionHalfAngle + fraction * (2.0f * visionHalfAngle);
            float dirX = std::cos(angle);
            float dirY = std::sin(angle);

            float hitX = guard.x;
            float hitY = guard.y;
            float stepSize = 6.0f;

            for (float dist = stepSize; dist <= visionRange; dist += stepSize) {
                float testX = guard.x + dirX * dist;
                float testY = guard.y + dirY * dist;
                int row = static_cast<int>(testY / tileSize);
                int col = static_cast<int>(testX / tileSize);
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

        float fade = ring.timeLeft / noiseShowTime;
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

        if (guard.state == stateAttack) {
            body.setFillColor(sf::Color(255, 40, 40));
            body.setOutlineThickness(2.5f);
            body.setOutlineColor(sf::Color(255, 255, 255));
        } else if (guard.state == stateChase) {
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
    if (player.takedownTimer > 0.0f) {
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
    sf::RectangleShape overlay({static_cast<float>(windowWidth), static_cast<float>(windowHeight)});
    overlay.setFillColor(sf::Color(14, 18, 24, 235));
    window.draw(overlay);

    sf::RectangleShape panel({520.0f, 320.0f});
    panel.setPosition({(windowWidth - 520.0f) / 2.0f, (windowHeight - 320.0f) / 2.0f});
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
    sf::RectangleShape overlay({static_cast<float>(windowWidth), static_cast<float>(windowHeight)});
    overlay.setFillColor(sf::Color(10, 10, 14, 175));
    window.draw(overlay);

    sf::RectangleShape box({360.0f, 120.0f});
    box.setPosition({(windowWidth - 360.0f) / 2.0f, (windowHeight - 120.0f) / 2.0f});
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

    float progress = rescueState.timer / rescueTime;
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
    sf::RectangleShape overlay({static_cast<float>(windowWidth), static_cast<float>(windowHeight)});
    overlay.setFillColor(sf::Color(10, 14, 12, 175));
    window.draw(overlay);

    sf::RectangleShape box({380.0f, 120.0f});
    box.setPosition({(windowWidth - 380.0f) / 2.0f, (windowHeight - 120.0f) / 2.0f});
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
    int floors[numFloors][gridRows][gridCols],
    int (*&currentFloor)[gridCols],
    std::vector<Guard>& guards,
    std::vector<Hostage>& hostages,
    std::vector<Body>& bodies,
    std::vector<Bullet>& bullets,
    std::vector<NoiseRing>& noiseRings,
    RescueState& rescueState,
    FloorSwitchState& switchState,
    sf::RenderWindow& window
) {
    player.x = tileCenterX(playerStartCol);
    player.y = tileCenterY(playerStartRow);
    player.radius = playerRadius;
    player.speed = playerSpeed;
    player.facingX = 1.0f;
    player.facingY = 0.0f;
    player.fireTimer = 0.0f;
    player.takedownTimer = 0.0f;
    player.maxHealth = playerMaxHealth;
    player.health = playerMaxHealth;
    player.currentFloor = 0;

    currentFloor = floors[player.currentFloor];

    setupGuards(guards);
    setupHostages(hostages);
    bodies.clear();
    bullets.clear();
    noiseRings.clear();

    rescueState.hostageIndex = -1;
    rescueState.timer = 0.0f;

    switchState.elevatorOpen = false;
    switchState.stairsOpen = false;
    switchState.cooldown = 0.0f;

    updateWindowTitle(window, player.currentFloor);
}

void drawFloorPrompt(
    sf::RenderWindow& window,
    const Player& player,
    int (*currentFloor)[gridCols],
    const FloorSwitchState& switchState,
    const sf::Font* font
) {
    if (switchState.elevatorOpen) {
        sf::RectangleShape panel({420.0f, 110.0f});
        panel.setPosition({(windowWidth - 420.0f) / 2.0f, windowHeight - 140.0f});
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

        for (int i = 0; i < numFloors; i++) {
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

    if (switchState.stairsOpen) {
        sf::RectangleShape panel({440.0f, 64.0f});
        panel.setPosition({(windowWidth - 440.0f) / 2.0f, windowHeight - 96.0f});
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

    int playerRow = static_cast<int>(player.y / tileSize);
    int playerCol = static_cast<int>(player.x / tileSize);
    int standingTile = getTileAt(currentFloor, playerRow, playerCol);

    if (standingTile == tileStairs || standingTile == tileElevator) {
        sf::RectangleShape hintBox({340.0f, 36.0f});
        hintBox.setPosition({(windowWidth - 340.0f) / 2.0f, windowHeight - 56.0f});
        hintBox.setFillColor(sf::Color(18, 22, 28, 210));
        hintBox.setOutlineThickness(1.0f);
        if (standingTile == tileStairs) {
            hintBox.setOutlineColor(sf::Color(180, 140, 50));
        } else {
            hintBox.setOutlineColor(sf::Color(55, 145, 170));
        }
        window.draw(hintBox);

        if (font != nullptr) {
            std::string hintText = standingTile == tileStairs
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
    sf::RenderWindow window(sf::VideoMode({windowWidth, windowHeight}), "Hostage Rescue - Floor 1");
    window.setFramerateLimit(targetFps);

    sf::Font uiFont;
    const sf::Font* fontPtr = nullptr;
    if (uiFont.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        fontPtr = &uiFont;
    }

    int floors[numFloors][gridRows][gridCols] = {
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
    int (*currentFloor)[gridCols] = floors[0];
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

    int gameState = gameStart;

    sf::Clock clock;

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        float deltaTime = clock.restart().asSeconds();
        if (deltaTime > maxFrameTime) {
            deltaTime = maxFrameTime;
        }

        if (gameState == gameStart) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter)) {
                gameState = gamePlaying;
            }
        } else if (gameState == gamePlaying) {
            handleFloorSwitching(player, floors, currentFloor, window, switchState, deltaTime);

            if (!switchState.elevatorOpen && !switchState.stairsOpen) {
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
                gameState = gameFailed;
            } else if (allHostagesFreed(hostages)) {
                gameState = gameComplete;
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
                gameState = gamePlaying;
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

        if (gameState == gameStart) {
            drawStartScreen(window, fontPtr);
        } else if (gameState == gameFailed) {
            drawMissionFailed(window, fontPtr);
        } else if (gameState == gameComplete) {
            drawMissionComplete(window, fontPtr);
        } else {
            drawFloorPrompt(window, player, currentFloor, switchState, fontPtr);
        }
        window.display();
    }

    return 0;
}
