#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <queue>
#include <ranges>
#include <set>
#include <string_view>

constexpr uint16_t N = 2048;
constexpr int16_t COS[4] = {1, 0, -1, 0};
constexpr int16_t SIN[4] = {0, 1, 0, -1};

uint16_t bfs(const std::array<std::set<uint16_t>, N>& cons,
             const uint16_t len, const uint16_t start, const uint16_t limit,
             std::array<uint16_t, N>& dist)
{
        std::queue<uint16_t> frontier;
        std::fill_n(dist.begin() + 1, len, UINT16_MAX);

        dist[start] = 0;
        frontier.push(start);
        uint16_t max_dist = 0;

        while (!frontier.empty())
        {
                const uint16_t u = frontier.front();
                frontier.pop();

                for (uint16_t v : cons[u])
                {
                        if (dist[v] == UINT16_MAX)
                        {
                                dist[v] = dist[u] + 1;
                                max_dist = dist[v];
                                frontier.push(v);
                        }
                }

                if (max_dist > limit)
                {
                        break;
                }
        }

        return max_dist;
}

uint16_t graph_center(const std::array<std::set<uint16_t>, N>& cons, const uint16_t len)
{
        std::array<uint16_t, N> dist;
        uint16_t best_ecc = UINT16_MAX;
        uint16_t center = 0;

        for (uint16_t start = 1; start <= len; start++)
        {
                if (cons[start].empty())
                {
                        continue;
                }

                const uint16_t max_dist = bfs(cons, len, start, best_ecc, dist);

                if (max_dist < best_ecc)
                {
                        best_ecc = max_dist;
                        center = start;
                }
        }

        return center;
}

std::array<std::array<uint16_t, 2>, N> get_layout(const std::array<std::set<uint16_t>, N>& cons, const uint16_t len)
{
        std::array<uint16_t, N> dist_a;
        std::array<uint16_t, N> dist_b;

        uint16_t corner_a = 0;
        for (uint16_t v = 1; v <= len && corner_a == 0; v++)
        {
                if (cons[v].size() == 2)
                {
                        corner_a = v;
                }
        }

        bfs(cons, len, corner_a, UINT16_MAX, dist_a);

        uint16_t corner_b = 0;
        for (uint16_t v = 1; v <= len; v++)
        {
                if (v == corner_a || cons[v].size() != 2)
                {
                        continue;
                }

                if (corner_b == 0 || dist_a[v] < dist_a[corner_b])
                {
                        corner_b = v;
                }
        }

        bfs(cons, len, corner_b, UINT16_MAX, dist_b);

        const uint16_t width = dist_a[corner_b];
        std::array<std::array<uint16_t, 2>, N> pos;

        for (uint16_t v = 1; v <= len; v++)
        {
                const uint16_t x = (dist_a[v] - dist_b[v] + width) / 2;
                const uint16_t y = (dist_a[v] + dist_b[v] - width) / 2;
                pos[v] = {x, y};
        }

        return pos;
}

std::array<uint16_t, 2> get_rotated_coord(const std::array<std::array<uint16_t, 2>, N>& pos,
                                          const uint16_t target, const uint16_t angle,
                                          const uint16_t anchor[2])
{
        const uint16_t turns = angle % 4;
        const int16_t mirror = angle < 4 ? -1 : 1;

        const int16_t dx = pos[target][0] - pos[1][0];
        const int16_t dy = mirror * (pos[target][1] - pos[1][1]);

        const int16_t rx = dx * COS[turns] - dy * SIN[turns];
        const int16_t ry = dx * SIN[turns] + dy * COS[turns];

        const uint16_t x = anchor[0] + rx;
        const uint16_t y = anchor[1] + ry;

        return {x, y};
}

uint16_t get_angle_rot(const std::array<std::array<uint16_t, 2>, N>& pos,
                       const uint16_t coord1[2], const uint16_t coord2[2], const uint16_t coord3[2])
{
        for (uint16_t angle = 0; angle < 8; angle++)
        {
                const std::array<uint16_t, 2> c2 = get_rotated_coord(pos, 2, angle, coord1);
                const std::array<uint16_t, 2> c3 = get_rotated_coord(pos, 3, angle, coord1);

                const bool match2 = (c2[0] == coord2[0]) && (c2[1] == coord2[1]);
                const bool match3 = (c3[0] == coord3[0]) && (c3[1] == coord3[1]);

                if (match2 && match3)
                {
                        return angle;
                }
        }

        return 0;
}

int main(void)
{
        std::ifstream file("../inputs/day6.txt");

        std::array<std::set<uint16_t>, N> cons;

        uint16_t count = 0;
        std::string line;
        while (std::getline(file, line))
        {
                const size_t dash_pos = line.find('-');
                const uint16_t left = std::stoi(line.substr(0, dash_pos));

                for (const auto w : std::string_view(line).substr(dash_pos + 1) | std::views::split(','))
                {
                        const std::string_view sv(w);
                        uint16_t right;
                        std::from_chars(sv.data(), sv.data() + sv.size(), right);
                        cons[left].insert(right);
                        cons[right].insert(left);
                        count = std::max({count, left, right});
                }
        }

        std::cout << graph_center(cons, count) << '\n';

        const std::array<std::array<uint16_t, 2>, N> pos = get_layout(cons, count);

        constexpr uint16_t PINNED_1[2] = {47, 30};
        constexpr uint16_t PINNED_2[2] = {29, 59};
        constexpr uint16_t PINNED_3[2] = {56, 35};
        const uint16_t angle = get_angle_rot(pos, PINNED_1, PINNED_2, PINNED_3);

        constexpr uint16_t TARGET = 2026;
        const std::array<uint16_t, 2> coord = get_rotated_coord(pos, TARGET, angle, PINNED_1);

        std::cout << coord[0] << ',' << coord[1] << '\n';

        return 0;
}
