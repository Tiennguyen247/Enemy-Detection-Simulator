#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

struct Vector2
{
    double x;
    double y;

    Vector2(double xVal = 0.0, double yVal = 0.0) : x(xVal), y(yVal) {}

    double DistanceTo(const Vector2 &other) const
    {
        double dx = other.x - x;
        double dy = other.y - y;
        return std::sqrt(dx * dx + dy * dy);
    }
};

struct Obstacle
{
    double minX;
    double minY;
    double maxX;
    double maxY;

    Obstacle(double x1, double y1, double x2, double y2)
        : minX(std::min(x1, x2)),
          minY(std::min(y1, y2)),
          maxX(std::max(x1, x2)),
          maxY(std::max(y1, y2)) {}

    bool IntersectsSegment(const Vector2 &start, const Vector2 &end) const
    {
        double tMin = 0.0;
        double tMax = 1.0;

        double dx = end.x - start.x;
        double dy = end.y - start.y;

        if (std::fabs(dx) < 1e-9)
        {
            if (start.x < minX || start.x > maxX)
            {
                return false;
            }
        }
        else
        {
            double invDx = 1.0 / dx;
            double t1 = (minX - start.x) * invDx;
            double t2 = (maxX - start.x) * invDx;
            if (t1 > t2)
            {
                std::swap(t1, t2);
            }
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            if (tMin > tMax)
            {
                return false;
            }
        }

        if (std::fabs(dy) < 1e-9)
        {
            if (start.y < minY || start.y > maxY)
            {
                return false;
            }
        }
        else
        {
            double invDy = 1.0 / dy;
            double t1 = (minY - start.y) * invDy;
            double t2 = (maxY - start.y) * invDy;
            if (t1 > t2)
            {
                std::swap(t1, t2);
            }
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            if (tMin > tMax)
            {
                return false;
            }
        }

        return true;
    }
};

enum DetectionReason
{
    REASON_DETECTED,
    REASON_OUT_OF_RANGE,
    REASON_LINE_OF_SIGHT_BLOCKED
};

struct DetectionResult
{
    bool detected;
    double distance;
    DetectionReason reason;

    DetectionResult(bool isDetected, double dist, DetectionReason detReason)
        : detected(isDetected), distance(dist), reason(detReason) {}
};

std::string ReasonToString(DetectionReason reason)
{
    switch (reason)
    {
    case REASON_DETECTED:
        return "Player detected";
    case REASON_OUT_OF_RANGE:
        return "Player outside vision range";
    case REASON_LINE_OF_SIGHT_BLOCKED:
        return "Line of sight blocked";
    default:
        return "Unknown";
    }
}

DetectionResult EvaluateDetection(const Vector2 &enemyPos,
                                  const Vector2 &playerPos,
                                  double visionRange,
                                  const std::vector<Obstacle> &obstacles)
{
    double dist = enemyPos.DistanceTo(playerPos);

    if (visionRange < 0.0 || dist > visionRange)
    {
        return DetectionResult(false, dist, REASON_OUT_OF_RANGE);
    }

    for (size_t i = 0; i < obstacles.size(); ++i)
    {
        if (obstacles[i].IntersectsSegment(enemyPos, playerPos))
        {
            return DetectionResult(false, dist, REASON_LINE_OF_SIGHT_BLOCKED);
        }
    }

    return DetectionResult(true, dist, REASON_DETECTED);
}

enum EnemyState
{
    STATE_IDLE,
    STATE_CHASING,
    STATE_SEARCHING
};

std::string StateToString(EnemyState state)
{
    switch (state)
    {
    case STATE_IDLE:
        return "IDLE";
    case STATE_CHASING:
        return "CHASING";
    case STATE_SEARCHING:
        return "SEARCHING";
    default:
        return "UNKNOWN";
    }
}

struct Enemy
{
    Vector2 position;
    double visionRange;
    EnemyState state;
    int searchDuration;
    int searchTimer;

    Enemy(const Vector2 &pos, double range, int searchSteps)
        : position(pos),
          visionRange(range),
          state(STATE_IDLE),
          searchDuration(searchSteps > 0 ? searchSteps : 1),
          searchTimer(0) {}

    void ResetState()
    {
        state = STATE_IDLE;
        searchTimer = 0;
    }

    void UpdateDetection(bool playerDetected)
    {
        if (playerDetected)
        {
            state = STATE_CHASING;
            searchTimer = 0;
            return;
        }

        if (state == STATE_CHASING)
        {
            state = STATE_SEARCHING;
            searchTimer = searchDuration;
        }
        else if (state == STATE_SEARCHING)
        {
            --searchTimer;
            if (searchTimer <= 0)
            {
                searchTimer = 0;
                state = STATE_IDLE;
            }
        }
    }
};

bool IsValidFiniteNumber(double value)
{
    return value == value && (value - value == 0.0);
}

bool ReadDouble(const std::string &prompt, double &outValue)
{
    std::cout << prompt;
    double input;
    if (!(std::cin >> input))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "[Invalid input] Please enter a valid number.\n";
        return false;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (!IsValidFiniteNumber(input))
    {
        std::cout << "[Invalid input] Number must be finite.\n";
        return false;
    }
    outValue = input;
    return true;
}

bool ReadInt(const std::string &prompt, int &outValue)
{
    std::cout << prompt;
    int input;
    if (!(std::cin >> input))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "[Invalid input] Please enter a valid integer.\n";
        return false;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    outValue = input;
    return true;
}

class Simulation
{
public:
    Simulation() : enemy_(Vector2(0.0, 0.0), 10.0, 3), player_(Vector2(5.0, 0.0))
    {
        Reset();
    }

    void Reset()
    {
        enemy_.position = Vector2(0.0, 0.0);
        enemy_.visionRange = 10.0;
        enemy_.searchDuration = 3;
        enemy_.ResetState();
        player_ = Vector2(5.0, 0.0);
        obstacles_.clear();
        obstacles_.push_back(Obstacle(2.0, -1.0, 3.0, 1.0));
        lastReason_ = REASON_OUT_OF_RANGE;
        lastDistance_ = enemy_.position.DistanceTo(player_);
        std::cout << "Simulation reset to default state.\n";
    }

    void StepDetection()
    {
        DetectionResult res = EvaluateDetection(enemy_.position, player_, enemy_.visionRange, obstacles_);
        enemy_.UpdateDetection(res.detected);
        lastDistance_ = res.distance;
        lastReason_ = res.reason;

        std::cout << std::fixed << std::setprecision(2)
                  << "Distance: " << res.distance
                  << " | Vision Range: " << enemy_.visionRange
                  << " | Result: " << ReasonToString(res.reason)
                  << " | State: " << StateToString(enemy_.state)
                  << " | Search Timer: " << enemy_.searchTimer << "\n";
    }

    void ConfigureEnemyPosition()
    {
        double x = 0.0;
        double y = 0.0;
        if (ReadDouble("Enter enemy X: ", x) && ReadDouble("Enter enemy Y: ", y))
        {
            enemy_.position = Vector2(x, y);
            std::cout << "Enemy position updated to (" << x << ", " << y << ").\n";
        }
    }

    void ConfigurePlayerPosition()
    {
        double x = 0.0;
        double y = 0.0;
        if (ReadDouble("Enter player X: ", x) && ReadDouble("Enter player Y: ", y))
        {
            player_ = Vector2(x, y);
            std::cout << "Player position updated to (" << x << ", " << y << ").\n";
        }
    }

    void ConfigureVisionRange()
    {
        double range = 0.0;
        if (!ReadDouble("Enter vision range (> 0): ", range))
        {
            return;
        }
        if (range <= 0.0)
        {
            std::cout << "[Invalid input] Vision range must be greater than 0.\n";
            return;
        }
        enemy_.visionRange = range;
        std::cout << "Vision range updated to " << enemy_.visionRange << ".\n";
    }

    void AddObstacle()
    {
        double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;
        if (!ReadDouble("Enter corner 1 X: ", x1) ||
            !ReadDouble("Enter corner 1 Y: ", y1) ||
            !ReadDouble("Enter corner 2 X: ", x2) ||
            !ReadDouble("Enter corner 2 Y: ", y2))
        {
            return;
        }
        if (std::fabs(x1 - x2) < 1e-9 || std::fabs(y1 - y2) < 1e-9)
        {
            std::cout << "[Invalid input] Obstacle must have non-zero width and height.\n";
            return;
        }
        obstacles_.push_back(Obstacle(x1, y1, x2, y2));
        std::cout << "Added obstacle #" << obstacles_.size() << ".\n";
    }

    void RemoveObstacle()
    {
        if (obstacles_.empty())
        {
            std::cout << "No obstacles to remove.\n";
            return;
        }
        PrintObstacles();
        int index = 0;
        if (!ReadInt("Enter obstacle number to remove: ", index))
        {
            return;
        }
        if (index < 1 || static_cast<size_t>(index) > obstacles_.size())
        {
            std::cout << "[Invalid input] Obstacle index out of range.\n";
            return;
        }
        obstacles_.erase(obstacles_.begin() + (index - 1));
        std::cout << "Removed obstacle #" << index << ".\n";
    }

    void PrintStatus() const
    {
        std::cout << "\n=== Current Simulation Status ===\n"
                  << std::fixed << std::setprecision(2)
                  << "Enemy Pos: (" << enemy_.position.x << ", " << enemy_.position.y << ")\n"
                  << "Player Pos: (" << player_.x << ", " << player_.y << ")\n"
                  << "Vision Range: " << enemy_.visionRange << "\n"
                  << "Last Distance: " << lastDistance_ << "\n"
                  << "Last Result: " << ReasonToString(lastReason_) << "\n"
                  << "Enemy State: " << StateToString(enemy_.state)
                  << " (Search Timer: " << enemy_.searchTimer << "/" << enemy_.searchDuration << ")\n";
        PrintObstacles();
    }

    void PrintObstacles() const
    {
        std::cout << "Obstacles (" << obstacles_.size() << "):\n";
        for (size_t i = 0; i < obstacles_.size(); ++i)
        {
            const Obstacle &o = obstacles_[i];
            std::cout << "  [" << (i + 1) << "] (" << o.minX << ", " << o.minY
                      << ") to (" << o.maxX << ", " << o.maxY << ")\n";
        }
    }

    void Run()
    {
        bool running = true;
        while (running)
        {
            std::cout << "\n--- Enemy Detection Simulator Menu ---\n"
                      << "1. Run detection update\n"
                      << "2. Set enemy position\n"
                      << "3. Set player position\n"
                      << "4. Set vision range\n"
                      << "5. Add obstacle\n"
                      << "6. Remove obstacle\n"
                      << "7. View current state\n"
                      << "8. Reset simulation\n"
                      << "9. Run automated QA suite\n"
                      << "0. Exit\n";

            int choice = -1;
            if (!ReadInt("Select option: ", choice))
            {
                continue;
            }

            switch (choice)
            {
            case 1:
                StepDetection();
                break;
            case 2:
                ConfigureEnemyPosition();
                break;
            case 3:
                ConfigurePlayerPosition();
                break;
            case 4:
                ConfigureVisionRange();
                break;
            case 5:
                AddObstacle();
                break;
            case 6:
                RemoveObstacle();
                break;
            case 7:
                PrintStatus();
                break;
            case 8:
                Reset();
                break;
            case 9:
                RunAutomatedTests();
                break;
            case 0:
                running = false;
                break;
            default:
                std::cout << "[Invalid input] Choose an option from 0 to 9.\n";
                break;
            }
        }
    }

private:
    Enemy enemy_;
    Vector2 player_;
    std::vector<Obstacle> obstacles_;
    DetectionReason lastReason_;
    double lastDistance_;

    void RunAutomatedTests()
    {
        int passed = 0;
        int total = 0;

        auto check = [&](bool cond, const std::string &label)
        {
            ++total;
            if (cond)
            {
                ++passed;
            }
            std::cout << (cond ? "[PASS] " : "[FAIL] ") << label << "\n";
        };

        std::vector<Obstacle> emptyObs;
        std::vector<Obstacle> wallObs;
        wallObs.push_back(Obstacle(2.0, -2.0, 4.0, 2.0));

        // Inside range, no obstacle
        DetectionResult r1 = EvaluateDetection(Vector2(0.0, 0.0), Vector2(5.0, 0.0), 10.0, emptyObs);
        check(r1.detected && r1.reason == REASON_DETECTED, "Inside range, no obstacle -> Detected");

        // Outside range
        DetectionResult r2 = EvaluateDetection(Vector2(0.0, 0.0), Vector2(12.0, 0.0), 10.0, emptyObs);
        check(!r2.detected && r2.reason == REASON_OUT_OF_RANGE, "Outside range -> Not detected");

        // Inside range, obstacle blocks visibility
        DetectionResult r3 = EvaluateDetection(Vector2(0.0, 0.0), Vector2(8.0, 0.0), 10.0, wallObs);
        check(!r3.detected && r3.reason == REASON_LINE_OF_SIGHT_BLOCKED, "Inside range, blocked -> Not detected");

        // Exact vision-range boundary (3-4-5 triangle)
        DetectionResult r4 = EvaluateDetection(Vector2(0.0, 0.0), Vector2(3.0, 4.0), 5.0, emptyObs);
        check(r4.detected && r4.reason == REASON_DETECTED, "Exact vision-range boundary -> Detected");

        // Zero distance
        DetectionResult r5 = EvaluateDetection(Vector2(2.0, 2.0), Vector2(2.0, 2.0), 5.0, emptyObs);
        check(r5.detected && r5.distance == 0.0, "Zero distance -> Detected with distance 0");

        // State transitions: IDLE -> CHASING -> SEARCHING -> CHASING -> SEARCHING -> IDLE
        Enemy e(Vector2(0.0, 0.0), 10.0, 2);
        check(e.state == STATE_IDLE, "Initial state -> IDLE");
        e.UpdateDetection(true);
        check(e.state == STATE_CHASING, "Detected -> CHASING");
        e.UpdateDetection(false);
        check(e.state == STATE_SEARCHING && e.searchTimer == 2, "Lost sight -> SEARCHING");
        e.UpdateDetection(true);
        check(e.state == STATE_CHASING && e.searchTimer == 0, "Regained sight while searching -> CHASING");
        e.UpdateDetection(false); // SEARCHING (2)
        e.UpdateDetection(false); // SEARCHING (1)
        e.UpdateDetection(false); // IDLE (0)
        check(e.state == STATE_IDLE && e.searchTimer == 0, "Search duration expired -> IDLE");

        std::cout << "QA Suite Passed: " << passed << " / " << total << "\n";
    }
};

int main()
{
    Simulation sim;
    sim.Run();
    return 0;
}