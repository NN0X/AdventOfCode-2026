#include <iostream>
#include <fstream>
#include <cstdint>
#include <bitset>

constexpr uint8_t map[] = {
        ['r'] = 0b000001,
        ['o'] = 0b000010,
        ['y'] = 0b000100,
        ['g'] = 0b001000,
        ['b'] = 0b010000,
        ['v'] = 0b100000,
        ['?'] = 0b111111
};

constexpr uint8_t BYTE = 8;

size_t count_instructions(const std::string& line)
{
        constexpr uint8_t N = 64;
        const size_t line_len = line.size();

        std::bitset<BYTE*N> bar;
        bar.set();
        for (size_t i = line_len; i-- > 0;)
        {
                bar = (bar << BYTE) | std::bitset<BYTE*N>(map[line[i]]);
        }

        size_t i = 1;
        for (; i < line_len; i++)
        {
                std::bitset<BYTE*N> folded = bar & ~((~bar) >> (BYTE * i));
                folded &= ~((~folded) >> (BYTE * i * 2));
                folded &= ~((~folded) >> (BYTE * i * 4));
                folded &= ~((~folded) >> (BYTE * i * 8));
                folded &= ~((~folded) >> (BYTE * i * 16));
                folded &= ~((~folded) >> (BYTE * i * 32));

                const uint16_t compare_shift = BYTE * (N - i);
                const std::bitset<BYTE*N> matched = folded << compare_shift;
                const bool same = (matched & ~(matched >> 1)).count() == i;

                if (same)
                {
                        break;
                }
        }

        return i;
}

template <size_t N>
size_t count_instructions_big(const std::string& line)
{
        const size_t line_len = line.size();

        std::bitset<BYTE*N> bar;
        bar.set();
        for (size_t i = line_len; i-- > 0;)
        {
                bar = (bar << BYTE) | std::bitset<BYTE*N>(map[line[i]]);
        }

        size_t i = 1;
        for (; i < line_len; i++)
        {
                std::bitset<BYTE*N> folded = bar;
                for (size_t k = i; k < line_len; k *= 2)
                {
                        folded &= ~((~folded) >> (BYTE * k));
                }

                const size_t compare_shift = BYTE * (N - i);
                const std::bitset<BYTE*N> matched = folded << compare_shift;
                const bool same = (matched & ~(matched >> 1)).count() == i;

                if (same)
                {
                        break;
                }
        }

        return i;
}


int main(void)
{
        std::ifstream file("../inputs/day4.txt");

        size_t count = 0;
        std::string whole = "";

        std::string line;
        while (std::getline(file, line))
        {
                whole+=line;
                count+=count_instructions(line);
        }

        std::cout << count << '\n';

        std::cout << count_instructions_big<1700>(whole);

        return 0;
}
