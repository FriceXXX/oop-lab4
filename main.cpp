#include "polygons.h"

#include <iostream>
#include <sstream>
#include <string>

int main() {
    PolygonCollection polygons;
    std::string line;
    while (true) {
        std::cout << "\n1 Add triangle  2 Add square  3 Add pentagon  4 List\n"
                     "5 Remove  6 Test point  7 Type-specific property  0 Exit\n> ";
        if (!std::getline(std::cin, line)) break;
        std::istringstream input(line);
        int action = -1;
        if (!(input >> action)) continue;
        if (action == 0) break;

        if (action >= 1 && action <= 3) {
            std::unique_ptr<Polygon> polygon;
            if (action == 1) polygon = std::make_unique<Triangle>();
            if (action == 2) polygon = std::make_unique<Square>();
            if (action == 3) polygon = std::make_unique<Pentagon>();
            std::cout << "Vertices in boundary order (x y pairs): ";
            if (!std::getline(std::cin, line)) break;
            std::istringstream fields(line);
            if ((fields >> *polygon) && (fields >> std::ws).eof()) {
                polygons.add(std::move(polygon));
            } else {
                std::cout << "Invalid vertices.\n";
            }
        } else if (action == 4) {
            for (std::size_t i = 0; i < polygons.size(); ++i) {
                std::cout << i << ": " << polygons.at(i) << '\n';
            }
            std::cout << "Total area: " << polygons.totalMetric() << '\n';
        } else if (action >= 5 && action <= 7) {
            std::cout << (action == 6 ? "Index and point (x y): " : "Index: ");
            if (!std::getline(std::cin, line)) break;
            std::istringstream fields(line);
            std::size_t index = 0;
            if (!(fields >> index) || index >= polygons.size()) {
                std::cout << "Invalid index.\n";
                continue;
            }
            if (action == 5) {
                polygons.remove(index);
                continue;
            }
            const auto& polygon = polygons.at(index);
            std::cout << std::boolalpha;
            if (action == 6) {
                Point point;
                if (fields >> point.x >> point.y) {
                    std::cout << "Contains point: " << polygon.containsPoint(point) << '\n';
                } else {
                    std::cout << "Invalid point.\n";
                }
            } else if (const auto* triangle = dynamic_cast<const Triangle*>(&polygon)) {
                std::cout << "Equilateral: " << triangle->isEquilateral() << '\n';
            } else if (const auto* square = dynamic_cast<const Square*>(&polygon)) {
                std::cout << "Side: " << square->side() << '\n';
            } else if (const auto* pentagon = dynamic_cast<const Pentagon*>(&polygon)) {
                std::cout << "Regular: " << pentagon->isRegular() << '\n';
            }
        } else {
            std::cout << "Unknown menu option.\n";
        }
    }
}
