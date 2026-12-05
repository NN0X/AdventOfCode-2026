#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <set>

std::string plain(const char a, const char b, const std::string& dsy)
{
        (void)b;

        return 0;
}

std::string mul(const char a, const char b, const std::string& dsy)
{
        (void)b;

        return 0;
}

std::string div(const char a, const char b, const std::string& dsy)
{
        (void)b;

        return 0;
}

std::string rep(const char a, const char b, const std::string& dsy)
{
        return 0;
}

std::string oct(const char a, const char b, const std::string& dsy)
{
        (void)a; (void)b;

        return 0;
}

std::string bksp(const char a, const char b, const std::string& dsy)
{
        (void)a; (void)b;

        return 0;
}

using Func = std::string(*)(const char, const char, const std::string&);
constexpr Func map[128] = {
        ['['] = plain,
        ['*'] = mul,
        ['/'] = div,
        ['>'] = rep,
        ['c'] = oct,
        ['s'] = bksp,
};

uint64_t compute_ops(const std::string& ops, const char a, const char b)
{
        std::string dsy = "";

        for (char c : ops)
        {
                dsy = map[c](a, b, dsy);
        }

        return std::stoi(dsy);
}

int main(void)
{
        //std::ifstream file("../inputs/day5.txt");
        std::ifstream file("test.txt");
        std::string line;
        std::getline(file, line);

        std::string ops_arr;
        ops_arr.reserve(100);

        std::string button;
        size_t prev_pos = 0;
        size_t pos = line.find(' ');
        while (pos != std::string::npos)
        {
                button = line.substr(prev_pos, pos - prev_pos);
                prev_pos = pos + 1;
                pos = line.find(' ', prev_pos);
                ops_arr += button[button.size() - 3];
        }
        button = line.substr(prev_pos, pos - prev_pos);
        ops_arr += button[button.size() - 3];
        std::sort(ops_arr.begin(), ops_arr.end());


        std::set<uint64_t> sums;
        do
        {
                sums.insert(compute_ops(ops_arr));
        } while (std::next_permutation(ops_arr.begin(), ops_arr.end()));

        return 0;
}
