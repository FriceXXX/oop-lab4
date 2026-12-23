#include "polygons.h"

#include <gtest/gtest.h>
#include <cmath>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <utility>

TEST(Polygon, TriangleAreaAndCenter) {
    const Triangle triangle({0, 0}, {4, 0}, {2, 3});
    EXPECT_DOUBLE_EQ(triangle.metric(), 6);
    EXPECT_DOUBLE_EQ(triangle.center().x, 2);
    EXPECT_DOUBLE_EQ(triangle.center().y, 1);
}

TEST(Polygon, SquareAreaAndSide) {
    const Square square({-1, -1}, {-1, 2}, {2, 2}, {2, -1});
    EXPECT_DOUBLE_EQ(square.metric(), 9);
    EXPECT_DOUBLE_EQ(square.side(), 3);
}

TEST(Polygon, PentagonAreaAndRegularity) {
    EXPECT_DOUBLE_EQ(Pentagon{}.metric(), 5);
    EXPECT_FALSE(Pentagon{}.isRegular());
    Point p[5];
    for (int i = 0; i < 5; ++i) {
        const auto angle = 2 * std::numbers::pi * i / 5;
        p[i] = {std::cos(angle), std::sin(angle)};
    }
    EXPECT_TRUE((Pentagon(p[0], p[1], p[2], p[3], p[4]).isRegular()));
}

TEST(Polygon, EquilateralTriangle) {
    const Triangle triangle({0, 0}, {2, 0}, {1, std::sqrt(3.0)});
    EXPECT_TRUE(triangle.isEquilateral());
    EXPECT_FALSE(Triangle{}.isEquilateral());
}

TEST(Polygon, DynamicCastFromCollection) {
    PolygonCollection polygons;
    polygons.add(std::make_unique<Square>());
    const Polygon* polygon = &polygons.at(0);
    EXPECT_NE(dynamic_cast<const Square*>(polygon), nullptr);
    EXPECT_EQ(dynamic_cast<const Triangle*>(polygon), nullptr);
}

TEST(Polygon, CollectionTotalsAndRemoval) {
    PolygonCollection polygons;
    EXPECT_EQ(polygons.totalMetric(), 0);
    polygons.add(std::make_unique<Triangle>());
    polygons.add(std::make_unique<Square>());
    polygons.add(std::make_unique<Pentagon>());
    EXPECT_DOUBLE_EQ(polygons.totalMetric(), 6.5);
    EXPECT_TRUE(polygons.remove(1));
    EXPECT_FALSE(polygons.remove(2));
    EXPECT_DOUBLE_EQ(polygons.totalMetric(), 5.5);
}

TEST(Polygon, CopiesKeepDynamicTypesAndOwnIndependentObjects) {
    PolygonCollection polygons;
    polygons.add(std::make_unique<Pentagon>());
    PolygonCollection copy = polygons;
    EXPECT_NE(&copy.at(0), &polygons.at(0));
    EXPECT_NE(dynamic_cast<const Pentagon*>(&copy.at(0)), nullptr);
    polygons.remove(0);
    PolygonCollection moved(std::move(copy));
    EXPECT_EQ(copy.size(), 0u);
    EXPECT_EQ(moved.size(), 1u);
}

TEST(Polygon, StreamOutputCanBeReadAgain) {
    const Triangle triangle({0, 0}, {4, 0}, {2, 3});
    std::stringstream stream;
    stream << triangle;
    EXPECT_NE(stream.str().find("Triangle 0 0 4 0 2 3"), std::string::npos);
    EXPECT_NE(stream.str().find("| area 6"), std::string::npos);
    Triangle copy;
    ASSERT_TRUE(stream >> copy);
    EXPECT_DOUBLE_EQ(copy.metric(), 6);
}

TEST(Polygon, ReadsRawCoordsAndRetainsObjectOnFailure) {
    Square square;
    std::istringstream valid("0 0 2 0 2 2 0 2");
    ASSERT_TRUE(valid >> square);
    EXPECT_DOUBLE_EQ(square.metric(), 4);
    std::istringstream invalid("0 0 3 0 3 2 0 2");
    EXPECT_FALSE(invalid >> square);
    EXPECT_DOUBLE_EQ(square.metric(), 4);
}

TEST(Polygon, ComparisonAndConversionUseMetric) {
    const Triangle triangle({0, 0}, {2, 0}, {0, 1});
    const Square square;
    EXPECT_EQ(triangle, square);
    EXPECT_NE(triangle, Pentagon{});
    EXPECT_DOUBLE_EQ(static_cast<double>(triangle), 1);
}

TEST(Polygon, RejectsDegenerateAndSelfIntersectingInput) {
    EXPECT_THROW((Triangle({0, 0}, {0, 0}, {1, 1})), std::invalid_argument);
    EXPECT_THROW((Square({0, 0}, {2, 0}, {2, 1}, {0, 1})), std::invalid_argument);
    EXPECT_THROW((Pentagon({0, 0}, {3, 3}, {0, 3}, {3, 0}, {2, -1})), std::invalid_argument);
}

TEST(Variant15, DetectsInsideOutsideEdgesAndVertices) {
    const Triangle triangle({0, 0}, {4, 0}, {0, 4});
    const Polygon& polygon = triangle;
    EXPECT_TRUE(polygon.containsPoint({1, 1}));
    EXPECT_TRUE(polygon.containsPoint({2, 2}));
    EXPECT_TRUE(polygon.containsPoint({0, 0}));
    EXPECT_FALSE(polygon.containsPoint({-1, 0}));
    EXPECT_FALSE(polygon.containsPoint({3, 2}));
}

TEST(Variant15, HandlesConcavityAndClockwiseOrder) {
    const Pentagon polygon({0, 0}, {0, 4}, {2, 2}, {4, 4}, {4, 0});
    EXPECT_TRUE(polygon.containsPoint({2, 1}));
    EXPECT_FALSE(polygon.containsPoint({2, 3}));
    EXPECT_TRUE(polygon.containsPoint({3, 3}));
    EXPECT_FALSE(polygon.containsPoint({5, 2}));
}

TEST(Variant15, ConvexSquareContainsCenterAndEdge) {
    const Square square;
    EXPECT_TRUE(square.containsPoint({0.5, 0.5}));
    EXPECT_TRUE(square.containsPoint({1, 0.5}));
    EXPECT_FALSE(square.containsPoint({1.00001, 0.5}));
}

TEST(Variant15, RayThroughVertexUsesHalfOpenEdges) {
    const Pentagon polygon({0, 0}, {4, 0}, {4, 4}, {2, 6}, {0, 4});
    EXPECT_TRUE(polygon.containsPoint({2, 4}));
    EXPECT_TRUE(polygon.containsPoint({0, 4}));
    EXPECT_FALSE(polygon.containsPoint({-1, 4}));
    EXPECT_FALSE(polygon.containsPoint({-1, 6}));
}
