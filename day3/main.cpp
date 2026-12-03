#include <iostream>
#include <fstream>
#include <cstdint>
#include <bitset>
#include <array>

constexpr bool map[128] = {
        ['#'] = true,
        ['.'] = false
};

constexpr uint8_t N = 141;

uint32_t count_aligned_squares(const std::array<std::bitset<N>, N>& forest)
{
        uint32_t count = 0;
        for (uint8_t row_i = 0; row_i < N; row_i++)
        {
                const std::bitset<N> row_bits_i = forest[row_i];
                for (uint8_t row_j = row_i + 1; row_j < N; row_j++)
                {
                        const std::bitset<N> row_bits_j = forest[row_j];
                        const std::bitset<N> rows_bits_and = row_bits_i & row_bits_j;
                        const uint8_t offset = row_j - row_i;
                        count += (rows_bits_and & (rows_bits_and >> offset)).count();
                }
        }

        return count;
}

uint32_t count_rotated_squares(const std::array<std::bitset<N>, N>& forest)
{
        uint32_t count = 0;
        for (uint8_t row_i = 0; row_i < N; row_i++)
        {
                const std::bitset<N> row_bits_i = forest[row_i];
                for (uint8_t row_j = row_i + 1; row_j < N; row_j++)
                {
                        const std::bitset<N> row_bits_j = forest[row_j];
                        const uint8_t offset_x = row_j - row_i;

                        for (uint8_t row_k = row_j; row_k - N; row_k++)
                        {
                                const std::bitset<N> row_bits_k = forest[row_k];
                                const uint8_t offset_y = row_k - row_j;
                                const uint8_t row_l = row_i + offset_y;
                                const std::bitset<N> row_bits_l = forest[row_l];

                                const std::bitset<N> rows_bits_and = row_bits_i & (row_bits_l >> offset_x) & (row_bits_j << offset_y);
                                const std::bitset<N> row_bits_k_shifted = (row_bits_k >> offset_x) << offset_y;

                                count += (rows_bits_and & row_bits_k_shifted).count();
                        }
                }
        }

        return count;
}

int main(void)
{
        std::ifstream file("../inputs/day3.txt");

        std::array<std::bitset<N>, N> forest;

        uint8_t row = 0;
        std::string line;
        while (std::getline(file, line))
        {
                for (uint8_t column = 0; column < N; column++)
                {
                        forest[row].set(column, map[line[column]]);
                }
                row++;
        }
        file.close();

        std::cout << count_aligned_squares(forest) << '\n' << count_rotated_squares(forest);

        return 0;
}
