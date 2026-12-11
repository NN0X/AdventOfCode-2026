#include <iostream>
#include <fstream>
#include <functional>
#include <array>
#include <cstdint>
#include <memory>

constexpr uint8_t N_INSTR = 12;

enum IFFlag : uint8_t
{
        GREATER,
        SMALLER,
        NONE
};

using Op = std::function<void(uint64_t&, uint64_t&, uint64_t, uint64_t)>;
using InstrData = std::array<std::unique_ptr<uint64_t>, 2>;
struct Instruction
{
        Op op;
        InstrData data;
        IFFlag compare_flag;
        uint64_t compare;
};

void add(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        (void)acc_value; (void)compare;
        operand_a += operand_b;
}

void add_if_greater(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        if (acc_value <= compare) return;
        operand_a += operand_b;
}

void add_if_smaller(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        if (acc_value >= compare) return;
        operand_a += operand_b;
}

void sub(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        (void)acc_value; (void)compare;
        operand_a -= operand_b;
}

void sub_if_greater(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        if (acc_value <= compare) return;
        operand_a -= operand_b;
}

void sub_if_smaller(uint64_t& operand_a, uint64_t& operand_b, uint64_t acc_value, uint64_t compare)
{
        if (acc_value >= compare) return;
        operand_a -= operand_b;
}



void parse_if(const std::string& line, Instruction& result)
{
        const size_t line_len = line.size();
        const size_t if_pos = line.find("if");
        const std::string if_stmt = line.substr(if_pos, line_len - if_pos);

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
        result.compare = std::stoi(line.substr(pos_op, line_len - pos_op));
}

void parse_add(const std::string& line, Instruction& result)
{
        const size_t pos_plus = line.find('+');
        const size_t pos_space_after = line.find(' ', pos_plus + 2);
        const uint64_t op_a = std::stoi(line.substr(pos_plus + 2, pos_space_after - pos_plus - 1));
        // TODO: logic for deciding op_a vs op_b + pointer stuff;
}

void parse_sub(const std::string& line, Instruction& result)
{
        // TODO:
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

using Instructions = std::array<Instruction, N_INSTR>;
int main(void)
{
        std::ifstream file("test.txt");

        Instructions instructions;

        uint8_t i_instr = 0;
        std::string line;
        while (std::getline(file, line))
        {
                Instruction instruction;
                parse_line(line, instruction);
                instructions[i_instr] = std::move(instruction);
        }

        return 0;
}
