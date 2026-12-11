#include <iostream>
#include <fstream>
#include <functional>
#include <array>
#include <cstdint>
#include <algorithm>
#include <limits>

constexpr uint8_t N_INSTR = 171;
constexpr size_t N_RANGES = 1 << 18;
constexpr int64_t RANGE_MIN = std::numeric_limits<int64_t>::min();
constexpr int64_t RANGE_MAX = std::numeric_limits<int64_t>::max();

enum IFFlag : uint8_t
{
        GREATER,
        SMALLER,
        NONE
};

enum OpType : uint8_t
{
        ADD,
        SUB
};

using Op = std::function<void(int64_t&, int64_t, int64_t, int64_t)>;
using InstrData = std::array<int64_t, 2>;

struct Instruction
{
        Op op;
        InstrData data;
        IFFlag compare_flag = NONE;
        OpType type;
};

using Range = std::array<int64_t, 2>;
using Ranges = std::array<Range, N_RANGES>;

void add(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        (void)acc_value; (void)compare;
        acc += operand;
}

void add_if_greater(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        if (acc_value <= compare) return;
        acc += operand;
}

void add_if_smaller(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        if (acc_value >= compare) return;
        acc += operand;
}

void sub(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        (void)acc_value; (void)compare;
        acc = operand - acc;
}

void sub_if_greater(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        if (acc_value <= compare) return;
        acc = operand - acc;
}

void sub_if_smaller(int64_t& acc, int64_t operand, int64_t acc_value, int64_t compare)
{
        if (acc_value >= compare) return;
        acc = operand - acc;
}

void parse_if(const std::string& line, Instruction& result)
{
        const size_t line_len = line.size();
        const size_t if_pos = line.find("if");

        IFFlag flag;
        size_t pos_op;
        if (line.contains('>'))
        {
                pos_op = line.find('>') + 1;
                flag = GREATER;
        }
        else
        {
                pos_op = line.find('<') + 1;
                flag = SMALLER;
        }

        result.compare_flag = flag;
        result.data[1] = std::stoll(line.substr(pos_op, line_len - pos_op));
}

void parse_add(const std::string& line, Instruction& result)
{
        const size_t pos_plus = line.find('+');
        const size_t pos_space_after = line.find(' ', pos_plus + 2);
        const int64_t operand = std::stoll(line.substr(pos_plus + 2, pos_space_after - pos_plus - 1));

        result.data[0] = operand;
        result.type = ADD;
        switch (result.compare_flag)
        {
                case GREATER: result.op = add_if_greater; break;
                case SMALLER: result.op = add_if_smaller; break;
                case NONE: result.op = add; break;
        }
}

void parse_sub(const std::string& line, Instruction& result)
{
        const size_t pos_plus = line.find(" - ");
        const size_t pos_space_before = line.find(' ', line.find('='));
        const int64_t operand = std::stoll(line.substr(pos_space_before + 1, pos_plus - pos_space_before - 1));

        result.data[0] = operand;
        result.type = SUB;
        switch (result.compare_flag)
        {
                case GREATER: result.op = sub_if_greater; break;
                case SMALLER: result.op = sub_if_smaller; break;
                case NONE: result.op = sub; break;
        }
}

void parse_line(const std::string& line, Instruction& result)
{
        if (line.contains("if"))
        {
                parse_if(line, result);
        }

        if (line.contains('+'))
        {
                parse_add(line, result);
        }
        else
        {
                parse_sub(line, result);
        }
}

bool intersect_range(Range& range, int64_t lo, int64_t hi)
{
        range[0] = std::max(range[0], lo);
        range[1] = std::min(range[1], hi);
        return range[0] <= range[1];
}

size_t invert_ranges(const Instruction& ins, const Ranges& ranges, size_t ranges_len, Ranges& result)
{
        const int64_t operand = ins.data[0];
        const int64_t compare = ins.data[1];

        int64_t cond_lo = RANGE_MIN;
        int64_t cond_hi = RANGE_MAX;
        switch (ins.compare_flag)
        {
                case GREATER: cond_lo = compare + 1; break;
                case SMALLER: cond_hi = compare - 1; break;
                case NONE: break;
        }

        size_t result_len = 0;
        for (size_t i = 0; i < ranges_len; i++)
        {
                const int64_t lo = ranges[i][0];
                const int64_t hi = ranges[i][1];

                Range range;
                switch (ins.type)
                {
                        case ADD: range = {lo - operand, hi - operand}; break;
                        case SUB: range = {operand - hi, operand - lo}; break;
                }

                if (intersect_range(range, cond_lo, cond_hi))
                {
                        result[result_len] = range;
                        result_len++;
                }

                range = ranges[i];
                bool unchanged = false;
                switch (ins.compare_flag)
                {
                        case GREATER: unchanged = intersect_range(range, RANGE_MIN, compare); break;
                        case SMALLER: unchanged = intersect_range(range, compare, RANGE_MAX); break;
                        case NONE: break;
                }

                if (unchanged)
                {
                        result[result_len] = range;
                        result_len++;
                }
        }

        return result_len;
}

size_t merge_ranges(Ranges& ranges, size_t ranges_len)
{
        std::sort(ranges.begin(), ranges.begin() + ranges_len);

        size_t merged_len = 0;
        for (size_t i = 0; i < ranges_len; i++)
        {
                if (merged_len > 0 && ranges[i][0] <= ranges[merged_len - 1][1] + 1)
                {
                        ranges[merged_len - 1][1] = std::max(ranges[merged_len - 1][1], ranges[i][1]);
                        continue;
                }

                ranges[merged_len] = ranges[i];
                merged_len++;
        }

        return merged_len;
}

using Instructions = std::array<Instruction, N_INSTR>;
int main(void)
{
        std::ifstream file("../inputs/day11.txt");

        Instructions instructions;

        uint8_t i_instr = 0;
        std::string line;
        while (std::getline(file, line))
        {
                Instruction instruction;
                parse_line(line, instruction);
                instructions[i_instr] = std::move(instruction);
                i_instr++;
        }

        int64_t acc = 2026;
        for (uint8_t i = 0; i < i_instr; i++)
        {
                const Instruction& ins = instructions[i];
                ins.op(acc, ins.data[0], acc, ins.data[1]);
        }

        std::cout << acc << '\n';

        static std::array<Ranges, 2> ranges;
        ranges[0][0] = {2026, 2026};
        size_t ranges_len = 1;
        for (uint8_t i = 0; i < i_instr; i++)
        {
                const Instruction& ins = instructions[i_instr - 1 - i];
                const Ranges& from = ranges[i % 2];
                Ranges& to = ranges[(i + 1) % 2];
                ranges_len = merge_ranges(to, invert_ranges(ins, from, ranges_len, to));
        }

        const Ranges& location_ids = ranges[i_instr % 2];
        int64_t count = 0;
        for (size_t i = 0; i < ranges_len; i++)
        {
                count += location_ids[i][1] - location_ids[i][0] + 1;
        }

        std::cout << count;

        return 0;
}
