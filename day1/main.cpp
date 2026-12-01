#include <iostream>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <array>

typedef struct Point
{
        uint16_t id;
        int count;
} Point;

int main(void)
{
        std::ifstream file("../inputs/day1.txt");
        std::stringstream buff;
        buff << file.rdbuf();
        file.close();

        std::array<Point, 1000> points = {0};
        while(!buff.eof())
        {
                char temp[3];
                buff.read(temp, 3);
                buff.get();
                int i = std::stoi(temp);
                points[i].id = i;
                points[i].count++;
        }

        std::sort(points.begin(), points.end(), [](const Point& a, const Point& b)
        {
                return a.count < b.count;
        });

        std::cout<< points[999].id * points[998].id * points[997].id << '\n';

        int i = 0;
        while (points[i].count == 0)
        {
                i++;
        }

        std::cout<< points[i].id * points[i + 1].id * points[i + 2].id;

        return 0;
}
