#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <algorithm>
#include <set>
#include <vector>

// this code is an abomination, but I just couldn't today

using Func = std::string(*)(const std::string&, const std::string&);

struct FuncPas
{
        Func fn;
        std::string button;
        std::string operator()(const std::string& dsy) const { return fn(button, dsy); }
};

std::string plain(const std::string& op_tok, const std::string& dsy)
{
        return std::to_string(std::stoull(dsy + op_tok[1]));
}

std::string mul(const std::string& op_tok, const std::string& dsy)
{
        return std::to_string(std::stoull(dsy) * std::stoull(op_tok.substr(2, 1)));
}

std::string div(const std::string& op_tok, const std::string& dsy)
{
        return std::to_string(std::stoull(dsy) / std::stoull(op_tok.substr(2, 1)));
}

std::string rep(const std::string& op_tok, const std::string& dsy)
{
        std::string cpy = std::string(dsy);
        std::replace(cpy.begin(), cpy.end(), op_tok[1], op_tok[4]);
        return std::to_string(std::stoull(cpy));
}

std::string oct(const std::string& op_tok, const std::string& dsy)
{
        (void)op_tok;

        uint64_t n = std::stoull(dsy);
        std::string cpy = "";
        do {
                cpy.insert(cpy.begin(), '0' + n % 8);
                n /= 8;
        } while (n);

        return cpy;
}

std::string back(const std::string& op_tok, const std::string& dsy)
{
        (void)op_tok;

        return dsy.size() == 1 ? "0" : dsy.substr(0, dsy.size() - 1);
}

constexpr Func map[128] = {
        ['['] = plain,
        ['*'] = mul,
        ['/'] = div,
        ['>'] = rep,
        ['c'] = oct,
        ['s'] = back,
};

size_t parse_buttons(std::vector<FuncPas>& ops_arr, const std::string& line)
{
        size_t num_buttons = 1;

        std::string button;
        size_t prev_pos = 0;
        size_t pos = line.find(' ');
        while (pos != std::string::npos)
        {
                button = line.substr(prev_pos, pos - prev_pos);
                prev_pos = pos + 1;
                pos = line.find(' ', prev_pos);
                const char op = button[button.size() - 3];
                ops_arr.push_back({map[op], button});
                num_buttons++;
        }

        button = line.substr(prev_pos, pos - prev_pos);
        const char op = button[button.size() - 3];
        ops_arr.push_back({map[op], button});

        return num_buttons;
}

uint64_t count_limited(const std::vector<FuncPas>& ops_arr, const uint8_t limit)
{
        std::set<uint64_t> sums = {0};
        std::set<std::string> dsys = {"0"};
        for (int press = 0; press < limit; press++)
        {
                std::set<std::string> next;
                for (const std::string& dsy : dsys)
                {
                        for (const FuncPas& op : ops_arr)
                        {
                                next.insert(op(dsy));
                        }
                }
                for (const std::string& dsy : next)
                {
                        sums.insert(std::stoull(dsy));
                }
                dsys = next;
        }

        uint64_t total = 0;
        for (uint64_t sum : sums)
        {
                total+=sum;
        }

        return total;
}

uint64_t count_unlimited_up_to(const std::vector<FuncPas>& ops_arr, const uint8_t up_to)
{
        std::set<uint64_t> sums = {0};
        std::set<std::string> dsys = {"0"};
        while (!dsys.empty())
        {
                std::set<std::string> next;
                for (const std::string& dsy : dsys)
                {
                        for (const FuncPas& op : ops_arr)
                        {
                                std::string res = op(dsy);
                                if (res.size() > up_to)
                                {
                                        continue;
                                }
                                if (sums.insert(std::stoull(res)).second)
                                {
                                        next.insert(res);
                                }
                        }
                }
                dsys = next;
        }

        uint64_t total = 0;
        for (uint64_t sum : sums)
        {
                total+=sum;
        }

        return total;
}

int main(void)
{
        std::ifstream file("../inputs/day5.txt");

        std::string line;
        std::getline(file, line);

        std::vector<FuncPas> ops_arr;
        ops_arr.reserve(100);
        size_t num_buttons = parse_buttons(ops_arr, line);

        std::cout << count_limited(ops_arr, 3) << '\n' << count_unlimited_up_to(ops_arr, 4);

        return 0;
}
