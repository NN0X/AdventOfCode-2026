#include <iostream>
#include <fstream>
#include <cstdint>
#include <array>
#include <set>
#include <memory>
#include <bit>

constexpr uint8_t N_ROWS = 140;
constexpr uint8_t N_COLS = 140;

enum Types : uint8_t
{
        OBSTRUCT,
        DAMAGED,
        VERTICAL,
        HORIZONTAL,
        BELOW_RIGHT,
        BELOW_LEFT,
        ABOVE_RIGHT,
        ABOVE_LEFT
};

constexpr Types map[128] = {
        ['.'] = DAMAGED,
        ['#'] = OBSTRUCT,
        ['|'] = VERTICAL,
        ['-'] = HORIZONTAL,
        ['F'] = BELOW_RIGHT,
        ['7'] = BELOW_LEFT,
        ['L'] = ABOVE_RIGHT,
        ['J'] = ABOVE_LEFT
};

using Grid = std::array<std::array<Types, N_COLS>, N_ROWS>;
using PoI = std::set<std::array<uint8_t, 2>>;
struct ParserOut
{
        Grid grid;
        PoI poi;
};

ParserOut parse(const std::string& path)
{
        Grid grid;
        PoI poi;
        poi.insert({0, 0});
        poi.insert({0, N_COLS - 1});

        poi.insert({N_ROWS - 1, 0});
        poi.insert({N_ROWS - 1, N_COLS - 1});

        std::ifstream file(path);
        std::string line;
        uint8_t row = 0;
        while(std::getline(file, line))
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        const Types type = map[line[col]];
                        grid[row][col] = type;
                        if (type != DAMAGED)
                        {
                                poi.insert({row, col});
                        }
                }
                row++;
        }

        return {grid, poi};
}

constexpr uint8_t CONNECTS[8] = {
        [VERTICAL] = 0b0011,
        [HORIZONTAL] = 0b1100,
        [BELOW_RIGHT] = 0b1010,
        [BELOW_LEFT] = 0b0110,
        [ABOVE_RIGHT] = 0b1001,
        [ABOVE_LEFT] = 0b0101
};

constexpr int8_t DR[4] = {-1, 1, 0, 0};
constexpr int8_t DC[4] = {0, 0, -1, 1};

constexpr uint8_t USES[4] = {
        [0] = 1 << VERTICAL | 1 << ABOVE_RIGHT | 1 << ABOVE_LEFT,
        [1] = 1 << VERTICAL | 1 << BELOW_RIGHT | 1 << BELOW_LEFT,
        [2] = 1 << HORIZONTAL | 1 << BELOW_LEFT | 1 << ABOVE_LEFT,
        [3] = 1 << HORIZONTAL | 1 << BELOW_RIGHT | 1 << ABOVE_RIGHT
};

Types deduce(const Grid& grid, uint8_t row, uint8_t col)
{
        uint8_t open = 0;
        uint8_t blocked = 0;

        for (uint8_t dir = 0; dir < 4; dir++)
        {
                const uint8_t next_row = row + DR[dir];
                const uint8_t next_col = col + DC[dir];

                if (next_row >= N_ROWS || next_col >= N_COLS || grid[next_row][next_col] == OBSTRUCT)
                {
                        blocked |= 1 << dir;
                        continue;
                }

                const Types neighbor = grid[next_row][next_col];
                if (neighbor == DAMAGED)
                {
                        continue;
                }

                if (CONNECTS[neighbor] & (1 << (dir ^ 1)))
                {
                        open |= 1 << dir;
                }
                else
                {
                        blocked |= 1 << dir;
                }
        }

        Types found = DAMAGED;
        for (Types type : {VERTICAL, HORIZONTAL, BELOW_RIGHT, BELOW_LEFT, ABOVE_RIGHT, ABOVE_LEFT})
        {
                if ((CONNECTS[type] & open) == open && (CONNECTS[type] & blocked) == 0)
                {
                        if (found != DAMAGED)
                        {
                                return DAMAGED;
                        }
                        found = type;
                }
        }

        return found;
}

using Domain = std::array<std::array<uint8_t, N_COLS>, N_ROWS>;
using Parent = std::array<uint16_t, N_ROWS * N_COLS>;

uint8_t narrow(const Domain& dom, uint8_t row, uint8_t col)
{
        uint8_t options = dom[row][col];

        for (uint8_t dir = 0; dir < 4; dir++)
        {
                const uint8_t next_row = row + DR[dir];
                const uint8_t next_col = col + DC[dir];
                const uint8_t neighbor = next_row < N_ROWS && next_col < N_COLS ? dom[next_row][next_col] : 0;

                if (!(neighbor & USES[dir ^ 1]))
                {
                        options &= ~USES[dir];
                }
                if (neighbor && !(neighbor & ~USES[dir ^ 1]))
                {
                        options &= USES[dir];
                }
        }

        return options;
}

void push_neighbors(const Domain& dom, PoI& poi, uint8_t row, uint8_t col)
{
        for (uint8_t dir = 0; dir < 4; dir++)
        {
                const uint8_t next_row = row + DR[dir];
                const uint8_t next_col = col + DC[dir];

                if (next_row < N_ROWS && next_col < N_COLS && dom[next_row][next_col] != 0)
                {
                        poi.insert({next_row, next_col});
                }
        }
}

bool narrow_all(Domain& dom, PoI& poi)
{
        while (!poi.empty())
        {
                const std::array<uint8_t, 2> p = *poi.begin();
                poi.erase(poi.begin());

                const uint8_t row = p[0];
                const uint8_t col = p[1];

                const uint8_t options = narrow(dom, row, col);
                if (options == dom[row][col])
                {
                        continue;
                }

                dom[row][col] = options;
                if (options == 0)
                {
                        return false;
                }
                push_neighbors(dom, poi, row, col);
        }

        return true;
}

uint16_t find(Parent& parent, uint16_t x)
{
        while (parent[x] != x)
        {
                x = parent[x] = parent[parent[x]];
        }
        return x;
}

bool join(const Domain& dom, Parent& parent, Parent& size, uint8_t row, uint8_t col, uint8_t dir, uint16_t total)
{
        const uint8_t next_row = row + DR[dir];
        const uint8_t next_col = col + DC[dir];

        if (next_row >= N_ROWS || next_col >= N_COLS || !(dom[row][col] & USES[dir]) || (dom[row][col] & ~USES[dir]))
        {
                return true;
        }

        const uint16_t x = find(parent, row * N_COLS + col);
        const uint16_t y = find(parent, next_row * N_COLS + next_col);
        if (x == y)
        {
                return size[x] == total;
        }

        parent[x] = y;
        size[y] += size[x];
        return true;
}

bool forbid(Domain& dom, Parent& parent, Parent& size, PoI& poi, uint8_t row, uint8_t col, uint8_t dir, uint16_t total)
{
        const uint8_t next_row = row + DR[dir];
        const uint8_t next_col = col + DC[dir];

        if (next_row >= N_ROWS || next_col >= N_COLS || !(dom[row][col] & USES[dir]) || !(dom[row][col] & ~USES[dir]))
        {
                return true;
        }

        const uint16_t x = find(parent, row * N_COLS + col);
        if (x != find(parent, next_row * N_COLS + next_col) || size[x] == total)
        {
                return true;
        }

        dom[row][col] &= ~USES[dir];
        dom[next_row][next_col] &= ~USES[dir ^ 1];
        poi.insert({row, col});
        poi.insert({next_row, next_col});
        return dom[row][col] != 0 && dom[next_row][next_col] != 0;
}

bool forbid_loops(Domain& dom, PoI& poi, uint16_t total)
{
        Parent parent;
        Parent size;
        for (uint16_t i = 0; i < N_ROWS * N_COLS; i++)
        {
                parent[i] = i;
                size[i] = 1;
        }

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        if (!join(dom, parent, size, row, col, 1, total) || !join(dom, parent, size, row, col, 3, total))
                        {
                                return false;
                        }
                }
        }

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        if (!forbid(dom, parent, size, poi, row, col, 1, total) || !forbid(dom, parent, size, poi, row, col, 3, total))
                        {
                                return false;
                        }
                }
        }

        return true;
}

void link(const Domain& dom, Parent& reach, uint8_t row, uint8_t col, uint8_t dir)
{
        const uint8_t next_row = row + DR[dir];
        const uint8_t next_col = col + DC[dir];

        if (next_row < N_ROWS && next_col < N_COLS && (dom[row][col] & USES[dir]))
        {
                reach[find(reach, row * N_COLS + col)] = find(reach, next_row * N_COLS + next_col);
        }
}

bool connected(const Domain& dom)
{
        Parent reach;
        for (uint16_t i = 0; i < N_ROWS * N_COLS; i++)
        {
                reach[i] = i;
        }

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        link(dom, reach, row, col, 1);
                        link(dom, reach, row, col, 3);
                }
        }

        uint16_t regions = 0;
        for (uint16_t i = 0; i < N_ROWS * N_COLS; i++)
        {
                regions += dom[i / N_COLS][i % N_COLS] != 1 << OBSTRUCT && find(reach, i) == i;
        }
        return regions == 1;
}

bool guess(Domain& dom, uint8_t row, uint8_t col, uint16_t total);

bool search(Domain& dom, PoI& poi, uint16_t total)
{
        while (!poi.empty())
        {
                if (!narrow_all(dom, poi) || !forbid_loops(dom, poi, total))
                {
                        return false;
                }
        }
        if (!connected(dom))
        {
                return false;
        }

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        if (dom[row][col] & (dom[row][col] - 1))
                        {
                                return guess(dom, row, col, total);
                        }
                }
        }

        return true;
}

bool guess(Domain& dom, uint8_t row, uint8_t col, uint16_t total)
{
        for (Types type : {VERTICAL, HORIZONTAL, BELOW_RIGHT, BELOW_LEFT, ABOVE_RIGHT, ABOVE_LEFT})
        {
                if (!(dom[row][col] & (1 << type)))
                {
                        continue;
                }

                auto next = std::make_unique<Domain>(dom);
                (*next)[row][col] = 1 << type;

                PoI poi;
                push_neighbors(*next, poi, row, col);
                if (search(*next, poi, total))
                {
                        dom = *next;
                        return true;
                }
        }

        return false;
}

void solve(Grid& grid)
{
        Domain dom;
        PoI poi;
        uint16_t total = 0;

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        const Types type = grid[row][col];
                        dom[row][col] = type == DAMAGED ? 0b11111100 : 1 << type;
                        total += type != OBSTRUCT;
                        poi.insert({row, col});
                }
        }

        search(dom, poi, total);

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        grid[row][col] = Types(std::countr_zero(dom[row][col]));
                }
        }
}

constexpr uint8_t base_costs[ABOVE_LEFT + 1] = {
        [OBSTRUCT] = 0,
        [DAMAGED] = 0,
        [VERTICAL] = 2,
        [HORIZONTAL] = 3,
        [BELOW_RIGHT] = 5,
        [BELOW_LEFT] = 7,
        [ABOVE_RIGHT] = 11,
        [ABOVE_LEFT] = 13
};

uint64_t compute_cost(const Grid& grid)
{
        uint64_t cost = 0;

        for (uint8_t row = 0; row < N_ROWS; row++)
        {
                for (uint8_t col = 0; col < N_COLS; col++)
                {
                        const uint32_t pos_factor = col*1000 + row + 1;
                        cost+=base_costs[grid[row][col]]*pos_factor;
                }
        }

        return cost;
}

int main(void)
{
        ParserOut p_out = parse("../inputs/day9.txt");
        Grid grid = p_out.grid;
        PoI poi = p_out.poi;

        while (!poi.empty())
        {
                const std::array<uint8_t, 2> p = *poi.begin();
                poi.erase(poi.begin());

                const uint8_t row = p[0];
                const uint8_t col = p[1];

                if (grid[row][col] == DAMAGED)
                {
                        grid[row][col] = deduce(grid, row, col);
                }

                if (grid[row][col] == DAMAGED)
                {
                        continue;
                }

                for (uint8_t dir = 0; dir < 4; dir++)
                {
                        const uint8_t next_row = row + DR[dir];
                        const uint8_t next_col = col + DC[dir];

                        if (next_row < N_ROWS && next_col < N_COLS && grid[next_row][next_col] == DAMAGED)
                        {
                                poi.insert({next_row, next_col});
                        }
                }
        }

        std::cout << compute_cost(grid) << '\n';

        solve(grid);
        std::cout << compute_cost(grid) << '\n';

        return 0;
}
