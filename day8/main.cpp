#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <cstdint>

uint32_t clamp(const int64_t x, const uint32_t N)
{
        return std::min((int64_t)1, std::max((int64_t)0, x - N + 1));
}

uint32_t sroot(const int64_t x, const uint32_t N)
{
        const double root = std::sqrt(1 + 8*std::max((int64_t)0, x - N));
        return std::floor((1 + root) / 2);
}

uint32_t reduce(const uint32_t x, const uint32_t N)
{
        const uint32_t sr = sroot(x, N);
        const int64_t div2 = ((uint64_t)sr * (sr + 3)) / 2;
        const uint32_t cl = clamp(x, N);
        return (1 - cl) * x + cl * (div2 + N - 2 - x);
}

uint32_t reduce_5(const uint32_t x, const uint32_t N)
{
        return reduce(reduce(reduce(reduce(reduce(x, N), N), N), N), N);
}

uint64_t clamp_big(const int64_t x, const uint32_t N)
{
        return std::min((int64_t)1, std::max((int64_t)0, x - N + 1));
}

uint64_t sroot_big(const int64_t x, const uint32_t N)
{
        const long double root = std::sqrt(1.0L + 8.0L * std::max((int64_t)0, x - N));
        return std::floor((1.0L + root) / 2.0L);
}

uint64_t reduce_big(const uint64_t x, const uint32_t N)
{
        const uint64_t sr = sroot_big(x, N);
        const int64_t div2 = (sr * (sr + 3)) / 2;
        const uint64_t cl = clamp_big(x, N);
        return (1 - cl) * x + cl * (div2 + N - 2 - x);
}

uint64_t reduce_7(const uint64_t x, const uint32_t N)
{
#define reduce reduce_big
        return reduce(reduce(reduce(reduce(reduce(reduce(reduce(x, N), N), N), N), N), N), N);
#undef reduce
}

int main(void)
{
        std::ifstream file("../inputs/day8.txt");

        std::string seed;
        std::getline(file, seed);
        size_t ddot = seed.find(':');
        seed = seed.substr(ddot + 2, seed.size() - ddot - 1);

        std::string line;
        std::getline(file, line);
        ddot = line.find(':');
        const uint32_t start = std::stoi(line.substr(ddot + 2, line.size() - ddot - 1));

        std::getline(file, line);
        ddot = line.find(':');
        const uint32_t len = std::stoi(line.substr(ddot + 2, line.size() - ddot - 1));

        std::string pass = "";
        const uint32_t ssize = seed.size();
        for (uint32_t i = start - 1; i < start + len - 1; i++)
        {
                pass+=seed[reduce_5(i, ssize)];
        }

        std::string pass_new = "";
        const uint64_t start_new = 100000000000000 + start;
        for (uint64_t i = start_new - 1; i < start_new + len - 1; i++)
        {
                pass_new+=seed[reduce_7(i, ssize)];
        }

        std::cout << pass << '\n' << pass_new;

        return 0;
}
