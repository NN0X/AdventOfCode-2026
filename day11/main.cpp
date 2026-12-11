#include <iostream>
#include <fstream>
#include <functional>
#include <array>
#include <cstdint>
#include <memory>

constexpr uint8_t N_INSTR = 12;

using Op = std::function<void(uint64_t&, uint64_t&, uint64_t, uint64_t)>;
using InstrData = std::array<std::unique_ptr<uint64_t>, 2>;
struct Instruction
{
        Op op;
        InstrData data;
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
        // TODO:
}

void parse_add(const std::string& line, Instruction& result)
{
        // TODO:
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
