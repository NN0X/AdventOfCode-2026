#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>

uint64_t plain(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        (void)b;

        n_digits++;
        return 0;
}

uint64_t mul(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        (void)b;

        return 0;
}

uint64_t div(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        (void)b;

        return 0;
}

uint64_t rep(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        return 0;
}

uint64_t oct(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        (void)a; (void)b;

        return 0;
}

uint64_t bksp(const uint8_t a, const uint8_t b, const uint64_t c, uint8_t& n_digits)
{
        (void)a; (void)b; (void)n_digits;

        return 0;
}

using Func = uint64_t(*)(const uint8_t, const uint8_t, const uint64_t, uint8_t&);
constexpr Func map[128] = {
        ['['] = plain,
        ['*'] = mul,
        ['/'] = div,
        ['>'] = rep,
        ['t'] = oct,
        ['p'] = bksp,
};

int main(void)
{
        //std::ifstream file("../inputs/day5.txt");
        std::ifstream file("test.txt");
        std::string line;
        std::getline(file, line);

        std::string button;
        size_t prev_pos = 0;
        size_t pos = line.find(' ');
        while (pos != std::string::npos)
        {
                button = line.substr(prev_pos, pos - prev_pos);
                std::cout << button << '\n';
                prev_pos = pos + 1;
                pos = line.find(' ', prev_pos);
                // TODO: push to array of ops
        }
        button = line.substr(prev_pos, pos - prev_pos);
        std::cout << button;

        return 0;
}
