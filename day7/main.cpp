#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <string_view>
#include <charconv>
#include <cmath>

std::string_view get_third_word(const std::string_view instruct, size_t& third_space)
{
        const size_t first_space = instruct.find(' ');
        const size_t second_space = instruct.find(' ', first_space + 1);
        third_space = instruct.find(' ', second_space + 1);

        return instruct.substr(second_space + 1, third_space - (second_space + 1));
}

constexpr double epsilon = 1e-9;

struct Unknown
{
        size_t id;
        double coefficient;
};

struct Point
{
        double x;
        double y;
        std::vector<Unknown> unknowns;
};

void add_unknown(Point& point, const size_t id, const double coefficient)
{
        for (size_t i = 0; i < point.unknowns.size(); ++i)
        {
                if (point.unknowns[i].id != id)
                {
                        continue;
                }

                point.unknowns[i].coefficient += coefficient;
                if (std::fabs(point.unknowns[i].coefficient) < epsilon)
                {
                        point.unknowns.erase(point.unknowns.begin() + i);
                }
                return;
        }

        point.unknowns.push_back({id, coefficient});
}

Point add(const Point& point, const Point& other, const double factor)
{
        Point sum = point;
        sum.x += factor * other.x;
        sum.y += factor * other.y;

        for (const Unknown& unknown : other.unknowns)
        {
                add_unknown(sum, unknown.id, factor * unknown.coefficient);
        }

        return sum;
}

Point at(const std::string_view instruct, const size_t third_space)
{
        const size_t comma = instruct.find(',');
        const std::string_view x_str = instruct.substr(third_space + 1, comma - third_space - 1);
        const std::string_view y_str = instruct.substr(comma + 1, instruct.find(' ', comma) - (comma + 1));

        int x;
        int y;
        std::from_chars(x_str.data(), x_str.data() + x_str.size(), x);
        std::from_chars(y_str.data(), y_str.data() + y_str.size(), y);

        Point point = Point();
        point.x = x;
        point.y = y;

        return point;
}

Point resolve(const std::unordered_map<std::string, std::string>& id_to_instruct,
              std::unordered_map<std::string, Point>& cache, const std::string_view id);

Point between(const std::unordered_map<std::string, std::string>& id_to_instruct,
              std::unordered_map<std::string, Point>& cache,
              const std::string_view instruct, const size_t third_space)
{
        const size_t fourth_space = instruct.find(' ', third_space + 1);
        const size_t fifth_space = instruct.find(' ', fourth_space + 1);
        const std::string_view first_id = instruct.substr(third_space + 1, fourth_space - third_space - 1);
        const std::string_view second_id = instruct.substr(fifth_space + 1);

        const Point first = resolve(id_to_instruct, cache, first_id);
        const Point second = resolve(id_to_instruct, cache, second_id);

        return add(add(Point(), first, 0.5), second, 0.5);
}

int to_int(std::string_view str)
{
        if (str.front() == '+')
        {
                str.remove_prefix(1);
        }

        int value;
        std::from_chars(str.data(), str.data() + str.size(), value);

        return value;
}

Point from(const std::unordered_map<std::string, std::string>& id_to_instruct,
           std::unordered_map<std::string, Point>& cache,
           const std::string_view instruct, const size_t third_space)
{
        const size_t second_space = instruct.rfind(' ', third_space - 1);
        const size_t comma = instruct.find(',', second_space);
        const size_t fourth_space = instruct.find(' ', third_space + 1);
        const std::string_view dx_str = instruct.substr(second_space + 1, comma - second_space - 1);
        const std::string_view dy_str = instruct.substr(comma + 1, third_space - comma - 1);
        const std::string_view id = instruct.substr(fourth_space + 1);

        Point point = resolve(id_to_instruct, cache, id);
        point.x += to_int(dx_str);
        point.y += to_int(dy_str);

        return point;
}

Point evaluate(const std::unordered_map<std::string, std::string>& id_to_instruct,
               std::unordered_map<std::string, Point>& cache, const std::string_view instruct)
{
        size_t third_space;
        const std::string_view instr_type = get_third_word(instruct, third_space);
        if (instr_type == "at")
        {
                return at(instruct, third_space);
        }
        else if (instr_type == "between")
        {
                return between(id_to_instruct, cache, instruct, third_space);
        }
        return from(id_to_instruct, cache, instruct, third_space);
}

Point resolve(const std::unordered_map<std::string, std::string>& id_to_instruct,
              std::unordered_map<std::string, Point>& cache, const std::string_view id)
{
        const std::string id_str(id);
        if (cache.count(id_str))
        {
                return cache.at(id_str);
        }

        Point point = Point();
        if (id_to_instruct.count(id_str))
        {
                point = evaluate(id_to_instruct, cache, id_to_instruct.at(id_str));
        }
        else
        {
                point.unknowns.push_back({cache.size(), 1});
        }

        cache[id_str] = point;

        return point;
}

void eliminate(Point& point, const Point& equation)
{
        const Unknown& pivot = equation.unknowns.front();
        for (const Unknown& unknown : point.unknowns)
        {
                if (unknown.id == pivot.id)
                {
                        point = add(point, equation, -unknown.coefficient / pivot.coefficient);
                        return;
                }
        }
}

int main(void)
{
        std::ifstream file("../inputs/day7.txt");
        //std::ifstream file("test.txt");

        std::unordered_map<std::string, std::string> id_to_instruct;
        std::vector<std::string> overwritten;

        std::string line;
        while(std::getline(file, line))
        {
                const std::string id = line.substr(0, line.find(' '));
                if (id_to_instruct.count(id))
                {
                        overwritten.push_back(id_to_instruct.at(id));
                }
                id_to_instruct[id] = line;
        }

        std::unordered_map<std::string, Point> cache;

        const Point coords_shovel = resolve(id_to_instruct, cache, "SHOVEL");
        Point coords_x = resolve(id_to_instruct, cache, "X");

        std::vector<Point> equations;
        for (const std::string& instruct : overwritten)
        {
                const Point subject = resolve(id_to_instruct, cache, instruct.substr(0, instruct.find(' ')));
                equations.push_back(add(subject, evaluate(id_to_instruct, cache, instruct), -1));
        }

        for (size_t i = 0; i < equations.size(); ++i)
        {
                if (equations[i].unknowns.empty())
                {
                        continue;
                }

                for (size_t j = i + 1; j < equations.size(); ++j)
                {
                        eliminate(equations[j], equations[i]);
                }
                eliminate(coords_x, equations[i]);
        }

        std::cout << std::lround(coords_shovel.x) << ',' << std::lround(coords_shovel.y) << '\n';
        std::cout << std::lround(coords_x.x) << ',' << std::lround(coords_x.y);

        return 0;
}
