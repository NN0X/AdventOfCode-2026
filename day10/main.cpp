#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_set>
#include <array>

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

const std::unordered_set<uint8_t> REG_BOUNDS = {7, 15};

using Region = std::vector<std::vector<Types>>;
using Regions = std::array<Region, 3>;
int main(void)
{
        std::ifstream file("test.txt");

        Regions regions;
        Region region;
        region.reserve(1024);

        std::string line;
        uint8_t i_line = 0;
        uint8_t i_region = 0;
        while (std::getline(file, line))
        {
                if (REG_BOUNDS.contains(i_line))
                {
                        regions[i_region] = std::move(region);
                        region.clear();
                        i_region++;
                        i_line++;
                        continue;
                }

                std::vector<Types> line_conv;
                line_conv.reserve(line.size());
                for (char c : line)
                {
                        line_conv.push_back(MAP[c]);
                }

                region.push_back(std::move(line_conv));
                i_line++;
        }
        regions[2] = std::move(region);

        for (const Region& n_region : regions)
        {
                // TODO: create connection map
        }

        // TODO: two-way BFS on connection map

        return 0;
}
