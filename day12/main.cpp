#include <iostream>
#include <fstream>
#include <array>
#include <string>
#include <cstdint>
#include <algorithm>
#include <limits>
#include <queue>
#include <vector>
#include <functional>

constexpr size_t MAX_ROOMS = 128;
constexpr size_t MAX_SIZE = 32;
constexpr size_t N_SIDES = 4;
constexpr uint8_t N_EXPANSIONS = 8;
constexpr char START_ROOM = 'T';
constexpr int64_t INF = std::numeric_limits<int64_t>::max() / 4;

enum Side : uint8_t
{
        LEFT,
        RIGHT,
        UP,
        DOWN
};

enum Block : uint8_t
{
        RECURSIVE,
        MUNDANE,
        DONE
};

using Cell = std::array<int32_t, 2>;
using Grid = std::array<std::array<char, MAX_SIZE>, MAX_SIZE>;
using SideDistances = std::array<std::array<int64_t, N_SIDES>, N_SIDES>;
using RoomDistances = std::array<SideDistances, MAX_ROOMS>;

constexpr std::array<Cell, N_SIDES> DIRECTIONS = {{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}};
constexpr std::array<Side, N_SIDES> OPPOSITE = {RIGHT, LEFT, DOWN, UP};

struct Room
{
        Grid recursive;
        Grid mundane;
        uint8_t recursive_size = 0;
        uint8_t mundane_size = 0;
        bool present = false;
};

using Rooms = std::array<Room, MAX_ROOMS>;

void parse_rooms(std::ifstream& file, Rooms& rooms)
{
        Room* room = nullptr;
        uint8_t block = DONE;
        bool in_block = false;

        std::string line;
        while (std::getline(file, line))
        {
                if (!line.empty() && line.back() == '\r') line.pop_back();

                if (line.starts_with("Room \""))
                {
                        room = &rooms[static_cast<uint8_t>(line[6])];
                        room->present = true;
                        block = RECURSIVE;
                        in_block = false;
                        continue;
                }

                if (line.empty())
                {
                        if (in_block) block++;
                        in_block = false;
                        continue;
                }

                if (room == nullptr || block == DONE) continue;
                in_block = true;

                Grid& grid = block == RECURSIVE ? room->recursive : room->mundane;
                uint8_t& size = block == RECURSIVE ? room->recursive_size : room->mundane_size;
                std::copy(line.begin(), line.end(), grid[size].begin());
                size++;
        }
}

Cell side_cell(uint8_t side, int32_t k, int32_t size)
{
        switch (side)
        {
                case LEFT: return {k, 0};
                case RIGHT: return {k, size - 1};
                case UP: return {0, k};
                case DOWN: return {size - 1, k};
        }
        return {0, 0};
}

SideDistances mundane_distances(const Room& room)
{
        const int32_t size = room.mundane_size;

        static std::array<std::array<int64_t, MAX_SIZE>, MAX_SIZE> dist;
        static std::array<Cell, MAX_SIZE * MAX_SIZE> queue;

        SideDistances result;
        for (uint8_t from = 0; from < N_SIDES; from++)
        {
                for (auto& row : dist) row.fill(INF);

                size_t head = 0;
                size_t tail = 0;
                for (int32_t k = 0; k < size; k++)
                {
                        const Cell cell = side_cell(from, k, size);
                        if (room.mundane[cell[0]][cell[1]] != '.' || dist[cell[0]][cell[1]] == 0) continue;
                        dist[cell[0]][cell[1]] = 0;
                        queue[tail] = cell;
                        tail++;
                }

                while (head < tail)
                {
                        const Cell cell = queue[head];
                        head++;

                        for (const Cell& direction : DIRECTIONS)
                        {
                                const int32_t r = cell[0] + direction[0];
                                const int32_t c = cell[1] + direction[1];
                                if (r < 0 || r >= size || c < 0 || c >= size) continue;
                                if (room.mundane[r][c] != '.' || dist[r][c] != INF) continue;

                                dist[r][c] = dist[cell[0]][cell[1]] + 1;
                                queue[tail] = {r, c};
                                tail++;
                        }
                }

                for (uint8_t to = 0; to < N_SIDES; to++)
                {
                        result[from][to] = INF;
                        for (int32_t k = 0; k < size; k++)
                        {
                                const Cell cell = side_cell(to, k, size);
                                result[from][to] = std::min(result[from][to], dist[cell[0]][cell[1]]);
                        }
                }
        }

        return result;
}

size_t node_index(int32_t r, int32_t c, uint8_t side, int32_t size)
{
        return (r * size + c) * N_SIDES + side;
}

SideDistances recursive_distances(const Room& room, const RoomDistances& children)
{
        using QueueEntry = std::pair<int64_t, size_t>;

        const int32_t size = room.recursive_size;

        static std::array<int64_t, MAX_SIZE * MAX_SIZE * N_SIDES> dist;

        SideDistances result;
        for (uint8_t from = 0; from < N_SIDES; from++)
        {
                dist.fill(INF);
                std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<>> queue;

                for (int32_t k = 0; k < size; k++)
                {
                        const Cell cell = side_cell(from, k, size);
                        const size_t node = node_index(cell[0], cell[1], from, size);
                        dist[node] = 0;
                        queue.push({0, node});
                }

                while (!queue.empty())
                {
                        const auto [d, node] = queue.top();
                        queue.pop();
                        if (d > dist[node]) continue;

                        const uint8_t side = node % N_SIDES;
                        const int32_t r = (node / N_SIDES) / size;
                        const int32_t c = (node / N_SIDES) % size;
                        const SideDistances& child = children[static_cast<uint8_t>(room.recursive[r][c])];

                        for (uint8_t other = 0; other < N_SIDES; other++)
                        {
                                const size_t next = node_index(r, c, other, size);
                                const int64_t next_dist = d + child[side][other];
                                if (next_dist >= dist[next]) continue;

                                dist[next] = next_dist;
                                queue.push({next_dist, next});
                        }

                        const int32_t nr = r + DIRECTIONS[side][0];
                        const int32_t nc = c + DIRECTIONS[side][1];
                        if (nr < 0 || nr >= size || nc < 0 || nc >= size) continue;

                        const size_t next = node_index(nr, nc, OPPOSITE[side], size);
                        if (d + 1 >= dist[next]) continue;

                        dist[next] = d + 1;
                        queue.push({d + 1, next});
                }

                for (uint8_t to = 0; to < N_SIDES; to++)
                {
                        result[from][to] = INF;
                        for (int32_t k = 0; k < size; k++)
                        {
                                const Cell cell = side_cell(to, k, size);
                                result[from][to] = std::min(result[from][to], dist[node_index(cell[0], cell[1], to, size)]);
                        }
                }
        }

        return result;
}

int main(void)
{
        std::ifstream file("../inputs/day12.txt");

        static Rooms rooms;
        parse_rooms(file, rooms);

        static std::array<RoomDistances, 2> distances;
        for (size_t name = 0; name < MAX_ROOMS; name++)
        {
                if (!rooms[name].present) continue;
                distances[0][name] = mundane_distances(rooms[name]);
        }

        for (uint8_t level = 0; level <= N_EXPANSIONS; level++)
        {
                const RoomDistances& from = distances[level % 2];
                RoomDistances& to = distances[(level + 1) % 2];
                for (size_t name = 0; name < MAX_ROOMS; name++)
                {
                        if (!rooms[name].present) continue;
                        to[name] = recursive_distances(rooms[name], from);
                }
        }

        const RoomDistances& final_distances = distances[(N_EXPANSIONS + 1) % 2];
        std::cout << final_distances[static_cast<uint8_t>(START_ROOM)][LEFT][RIGHT] << '\n';

        return 0;
}
