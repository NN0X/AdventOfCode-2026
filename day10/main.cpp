#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <queue>
#include <algorithm>
#include <numeric>
#include <limits>
#include <cstdint>
#include <unordered_map>

enum Types : uint8_t
{
        PATH = 0,
        CRYSTAL,
        ROBOT,
        SHELTER
};

constexpr Types MAP[128] = {
        ['.'] = PATH,
        ['#'] = CRYSTAL,
        ['@'] = ROBOT,
        ['S'] = SHELTER
};

constexpr uint8_t REGION_COUNT = 5;
constexpr std::array<uint16_t, REGION_COUNT - 1> REG_BOUNDS = {9, 17, 27, 45};

constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();
constexpr int64_t INFINITE = std::numeric_limits<int64_t>::max();

struct Position
{
        uint8_t y;
        uint8_t x;

        bool operator==(const Position&) const = default;
};

struct Direction
{
        int8_t y;
        int8_t x;
};

constexpr std::array<Direction, 4> DIRECTIONS = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};

using Region = std::vector<std::vector<Types>>;
using Regions = std::array<Region, REGION_COUNT>;
using Positions = std::vector<Position>;
using Connections = std::vector<std::vector<Positions>>;
using Steps = std::vector<std::vector<uint32_t>>;
using Distances = std::vector<std::vector<uint32_t>>;

struct Network
{
        Connections connections;
        Positions robots;
        Positions shelters;
};

struct PositionsHash
{
        size_t operator()(const Positions& positions) const
        {
                size_t hash = 0;
                for (const Position& position : positions)
                {
                        hash = hash * 65537 + (position.y << 8 | position.x);
                }

                return hash;
        }
};

struct Candidate
{
        uint32_t priority;
        uint32_t remaining;
        Positions robots;

        bool operator>(const Candidate& other) const
        {
                if (priority != other.priority)
                {
                        return priority > other.priority;
                }

                return remaining > other.remaining;
        }
};

struct Matching
{
        const Distances& distances;
        std::vector<int64_t> robot_potential;
        std::vector<int64_t> shelter_potential;
        std::vector<uint16_t> owner;
        std::vector<uint16_t> previous;
        std::vector<int64_t> slack;
        std::vector<bool> visited;
};

bool is_walkable(Types type)
{
        return type == PATH || type == SHELTER;
}

void connect(Positions& cell, const Region& region, uint8_t y, uint8_t x)
{
        if (y >= region.size() || x >= region[y].size())
        {
                return;
        }

        if (is_walkable(region[y][x]))
        {
                cell.push_back({y, x});
        }
}

Network create_network(const Region& region)
{
        Network network;
        network.connections.assign(region.size(), std::vector<Positions>(region[0].size()));

        for (uint8_t y = 0; y < region.size(); y++)
        {
                for (uint8_t x = 0; x < region[y].size(); x++)
                {
                        switch (region[y][x])
                        {
                        case CRYSTAL:
                                continue;
                        case SHELTER:
                                network.shelters.push_back({y, x});
                                continue;
                        case ROBOT:
                                network.robots.push_back({y, x});
                                break;
                        case PATH:
                                break;
                        }

                        Positions& cell = network.connections[y][x];
                        connect(cell, region, y - 1, x);
                        connect(cell, region, y + 1, x);
                        connect(cell, region, y, x - 1);
                        connect(cell, region, y, x + 1);
                }
        }

        return network;
}

Steps bfs(const Connections& connections, Position start)
{
        Steps steps(connections.size(), std::vector<uint32_t>(connections[0].size(), UNVISITED));
        std::queue<Position> queue;

        steps[start.y][start.x] = 0;
        queue.push(start);
        while (!queue.empty())
        {
                const Position cell = queue.front();
                queue.pop();

                for (const Position& next : connections[cell.y][cell.x])
                {
                        if (steps[next.y][next.x] != UNVISITED)
                        {
                                continue;
                        }

                        steps[next.y][next.x] = steps[cell.y][cell.x] + 1;
                        queue.push(next);
                }
        }

        return steps;
}

Distances measure(const Network& network)
{
        Distances distances(network.robots.size(), std::vector<uint32_t>(network.shelters.size()));

        for (uint16_t i_robot = 0; i_robot < network.robots.size(); i_robot++)
        {
                const Steps steps = bfs(network.connections, network.robots[i_robot]);
                for (uint16_t i_shelter = 0; i_shelter < network.shelters.size(); i_shelter++)
                {
                        const Position& shelter = network.shelters[i_shelter];
                        distances[i_robot][i_shelter] = steps[shelter.y][shelter.x];
                }
        }

        return distances;
}

int64_t reduced_cost(const Matching& matching, uint16_t robot, uint16_t shelter)
{
        const int64_t distance = matching.distances[robot - 1][shelter - 1];
        return distance - matching.robot_potential[robot] - matching.shelter_potential[shelter];
}

uint16_t find_closest_shelter(Matching& matching, uint16_t current)
{
        const uint16_t robot = matching.owner[current];
        uint16_t closest = 0;
        int64_t closest_slack = INFINITE;
        for (uint16_t shelter = 1; shelter < matching.owner.size(); shelter++)
        {
                if (matching.visited[shelter])
                {
                        continue;
                }

                const int64_t cost = reduced_cost(matching, robot, shelter);
                if (cost < matching.slack[shelter])
                {
                        matching.slack[shelter] = cost;
                        matching.previous[shelter] = current;
                }
                if (matching.slack[shelter] < closest_slack)
                {
                        closest_slack = matching.slack[shelter];
                        closest = shelter;
                }
        }

        return closest;
}

void update_potentials(Matching& matching, int64_t delta)
{
        for (uint16_t shelter = 0; shelter < matching.owner.size(); shelter++)
        {
                if (matching.visited[shelter])
                {
                        matching.robot_potential[matching.owner[shelter]] += delta;
                        matching.shelter_potential[shelter] -= delta;
                }
                else
                {
                        matching.slack[shelter] -= delta;
                }
        }
}

void add_robot(Matching& matching, uint16_t robot)
{
        std::fill(matching.slack.begin(), matching.slack.end(), INFINITE);
        std::fill(matching.visited.begin(), matching.visited.end(), false);
        matching.owner[0] = robot;

        uint16_t current = 0;
        while (matching.owner[current] != 0)
        {
                matching.visited[current] = true;
                const uint16_t next = find_closest_shelter(matching, current);
                update_potentials(matching, matching.slack[next]);
                current = next;
        }

        while (current != 0)
        {
                const uint16_t previous = matching.previous[current];
                matching.owner[current] = matching.owner[previous];
                current = previous;
        }
}

uint64_t best_assignment(const Distances& distances, uint16_t shelter_count)
{
        Matching matching = {
                .distances = distances,
                .robot_potential = std::vector<int64_t>(distances.size() + 1),
                .shelter_potential = std::vector<int64_t>(shelter_count + 1),
                .owner = std::vector<uint16_t>(shelter_count + 1),
                .previous = std::vector<uint16_t>(shelter_count + 1),
                .slack = std::vector<int64_t>(shelter_count + 1),
                .visited = std::vector<bool>(shelter_count + 1)
        };

        for (uint16_t robot = 1; robot <= distances.size(); robot++)
        {
                add_robot(matching, robot);
        }

        uint64_t cost = 0;
        for (uint16_t shelter = 1; shelter <= shelter_count; shelter++)
        {
                if (matching.owner[shelter] != 0)
                {
                        cost += distances[matching.owner[shelter] - 1][shelter - 1];
                }
        }

        return cost;
}

Positions move(const Region& region, const Positions& robots, Direction direction)
{
        Positions moved = robots;
        for (Position& robot : moved)
        {
                const uint8_t y = robot.y + direction.y;
                const uint8_t x = robot.x + direction.x;
                if (region[y][x] != CRYSTAL)
                {
                        robot = {y, x};
                }
        }

        return moved;
}

Steps shelter_distances(const Region& region, const Positions& shelters)
{
        Steps steps(region.size(), std::vector<uint32_t>(region[0].size(), UNVISITED));
        std::queue<Position> queue;

        for (const Position& shelter : shelters)
        {
                steps[shelter.y][shelter.x] = 0;
                queue.push(shelter);
        }

        while (!queue.empty())
        {
                const Position cell = queue.front();
                queue.pop();

                for (const Direction& direction : DIRECTIONS)
                {
                        const uint8_t y = cell.y + direction.y;
                        const uint8_t x = cell.x + direction.x;
                        if (region[y][x] == CRYSTAL || steps[y][x] != UNVISITED)
                        {
                                continue;
                        }

                        steps[y][x] = steps[cell.y][cell.x] + 1;
                        queue.push({y, x});
                }
        }

        return steps;
}

uint32_t estimate(const Steps& distances, const Positions& robots)
{
        uint32_t longest = 0;
        for (const Position& robot : robots)
        {
                longest = std::max(longest, distances[robot.y][robot.x]);
        }

        return longest;
}

uint32_t shared_path_length(const Region& region, const Network& network)
{
        const Steps distances = shelter_distances(region, network.shelters);
        const uint32_t start_remaining = estimate(distances, network.robots);

        std::unordered_map<Positions, uint32_t, PositionsHash> costs = {{network.robots, 0}};
        std::priority_queue<Candidate, std::vector<Candidate>, std::greater<>> queue;
        queue.push({start_remaining, start_remaining, network.robots});
        while (!queue.empty())
        {
                const Candidate candidate = queue.top();
                queue.pop();

                const uint32_t cost = costs[candidate.robots];
                if (candidate.remaining == 0)
                {
                        return cost;
                }

                for (const Direction& direction : DIRECTIONS)
                {
                        Positions next = move(region, candidate.robots, direction);
                        if (costs.contains(next) && costs[next] <= cost + 1)
                        {
                                continue;
                        }

                        const uint32_t remaining = estimate(distances, next);
                        costs[next] = cost + 1;
                        queue.push({cost + 1 + remaining, remaining, std::move(next)});
                }
        }

        return UNVISITED;
}

int main(void)
{
        std::ifstream file("../inputs/day10.txt");

        Regions regions;
        uint16_t region_start = 0;
        for (uint8_t i_bound = 0; i_bound < REG_BOUNDS.size(); i_bound++)
        {
                regions[i_bound].reserve(REG_BOUNDS[i_bound] - region_start);
                region_start = REG_BOUNDS[i_bound] + 1;
        }

        std::string line;
        uint16_t i_line = 0;
        uint8_t i_region = 0;
        while (std::getline(file, line))
        {
                if (i_region < REG_BOUNDS.size() && i_line == REG_BOUNDS[i_region])
                {
                        i_region++;
                        i_line++;
                        continue;
                }

                std::vector<Types> line_conv;
                line_conv.reserve(line.size());
                for (uint8_t c : line)
                {
                        line_conv.push_back(MAP[c]);
                }

                regions[i_region].push_back(std::move(line_conv));
                i_line++;
        }

        std::array<Network, REGION_COUNT> networks;
        i_region = 0;
        for (const Region& n_region : regions)
        {
                networks[i_region] = create_network(n_region);
                i_region++;
        }

        uint64_t product = 1;
        for (const Network& network : networks)
        {
                const Distances distances = measure(network);
                product *= best_assignment(distances, network.shelters.size());
        }

        std::cout << product << '\n';

        uint64_t shared_product = 1;
        i_region = 0;
        for (const Network& network : networks)
        {
                shared_product *= shared_path_length(regions[i_region], network);
                i_region++;
        }

        std::cout << shared_product << '\n';

        return 0;
}
