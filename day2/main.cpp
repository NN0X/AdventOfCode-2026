#include <iostream>
#include <fstream>
#include <cstdint>

typedef enum Waypoint {
        RED = 0,
        ORANGE = 1,
        YELLOW = 2,
        GREEN = 3,
        BLUE = 4,
        VIOLET = 5
} Waypoint;

constexpr Waypoint map[128] = {
        ['r'] = RED,
        ['o'] = ORANGE,
        ['y'] = YELLOW,
        ['g'] = GREEN,
        ['b'] = BLUE,
        ['v'] = VIOLET
};


inline uint8_t calc_distance(Waypoint current, Waypoint next)
{
        int8_t difference = current - next;
        int8_t sign = (difference >> 7) & 1;
        uint8_t bigger = current - sign*difference;
        uint8_t smaller = next + sign*difference;
        uint8_t distance = sign*(bigger - smaller) + ((sign ^ 1) * (6 - bigger + smaller));

        return distance;
}

int main(void)
{
        std::ifstream file("../inputs/day2.txt");
        std::string line;
        std::getline(file, line);
        file.close();

        uint16_t counts[6] = {0};

        Waypoint current = RED;
        uint16_t total = 0;
        for (char c : line)
        {
                counts[map[c]]++;
                Waypoint next = map[c];
                total += calc_distance(current, next);
                current = next;
        }

        std::cout << total << '\n';

        std::string sorted = std::string(counts[RED], 'r')
                                + std::string(counts[VIOLET], 'v')
                                + std::string(counts[BLUE], 'b')
                                + std::string(counts[GREEN], 'g')
                                + std::string(counts[YELLOW], 'y')
                                + std::string(counts[ORANGE], 'o');

        current = RED;
        total = 0;
        for (char c : sorted)
        {
                Waypoint next = map[c];
                total += calc_distance(current, next);
                current = next;
        }
        std::cout << total;

        return 0;
}
