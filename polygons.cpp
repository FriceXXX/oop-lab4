#include "polygons.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
bool finite(Point point) noexcept {
    return std::isfinite(point.x) && std::isfinite(point.y);
}

long double cross(Point a, Point b, Point c) noexcept {
    const long double x = static_cast<long double>(b.x) - a.x;
    const long double y = static_cast<long double>(b.y) - a.y;
    return x * (static_cast<long double>(c.y) - a.y)
         - y * (static_cast<long double>(c.x) - a.x);
}

double distance(Point a, Point b) noexcept {
    return std::hypot(b.x - a.x, b.y - a.y);
}

long double signedAreaTwice(const Point* points, std::size_t count) noexcept {
    long double sum = 0;
    for (std::size_t i = 1; i + 1 < count; ++i) {
        sum += cross(points[0], points[i], points[i + 1]);
    }
    return sum;
}

bool onSegment(Point a, Point b, Point p) noexcept {
    return cross(a, b, p) == 0
        && p.x >= std::min(a.x, b.x) && p.x <= std::max(a.x, b.x)
        && p.y >= std::min(a.y, b.y) && p.y <= std::max(a.y, b.y);
}

bool oppositeSigns(long double a, long double b) noexcept {
    return (a < 0 && b > 0) || (a > 0 && b < 0);
}

bool intersects(Point a, Point b, Point c, Point d) noexcept {
    return (oppositeSigns(cross(a, b, c), cross(a, b, d))
            && oppositeSigns(cross(c, d, a), cross(c, d, b)))
        || onSegment(a, b, c) || onSegment(a, b, d)
        || onSegment(c, d, a) || onSegment(c, d, b);
}

bool simplePolygon(const Point* points, std::size_t count) noexcept {
    for (std::size_t i = 0; i < count; ++i) {
        if (!finite(points[i])) return false;
        for (std::size_t j = 0; j < i; ++j) {
            if (points[i].x == points[j].x && points[i].y == points[j].y) return false;
        }
    }
    const auto area = std::abs(signedAreaTwice(points, count)) / 2;
    if (!(area > 0 && area <= std::numeric_limits<double>::max())) return false;

    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 2; j < count; ++j) {
            const auto next = (j + 1) % count;
            if (next != i && intersects(points[i], points[i + 1], points[j], points[next])) {
                return false;
            }
        }
        const auto next = (i + 1) % count;
        const auto after = (i + 2) % count;
        if (onSegment(points[i], points[next], points[after])
            || onSegment(points[next], points[after], points[i])) {
            return false;
        }
    }
    return true;
}

double turningCosine(Point a, Point b, Point c) noexcept {
    const auto ab = distance(a, b);
    const auto bc = distance(b, c);
    return ((b.x - a.x) / ab) * ((c.x - b.x) / bc)
         + ((b.y - a.y) / ab) * ((c.y - b.y) / bc);
}
}

Polygon::operator double() const noexcept {
    return metric();
}

bool Polygon::operator==(const Polygon& other) const noexcept {
    return std::abs(metric() - other.metric()) <= 1e-6;
}

std::ostream& operator<<(std::ostream& out, const Polygon& polygon) {
    polygon.print(out);
    return out;
}

std::istream& operator>>(std::istream& in, Polygon& polygon) {
    polygon.read(in);
    return in;
}

VertexPolygon::VertexPolygon(std::initializer_list<Point> points) : count_(points.size()) {
    if (count_ < 3 || count_ > 5 || !simplePolygon(points.begin(), count_)) {
        throw std::invalid_argument("Expected a simple polygon of nonzero area");
    }
    std::copy(points.begin(), points.end(), vertices_);
}

const Point* VertexPolygon::vertices() const noexcept {
    return vertices_;
}

double VertexPolygon::metric() const noexcept {
    return static_cast<double>(std::abs(signedAreaTwice(vertices_, count_)) / 2);
}

Point VertexPolygon::center() const noexcept {
    long double x = 0;
    long double y = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        x += static_cast<long double>(vertices_[i].x) / count_;
        y += static_cast<long double>(vertices_[i].y) / count_;
    }
    return {static_cast<double>(x), static_cast<double>(y)};
}

bool VertexPolygon::containsPoint(Point point) const noexcept {
    if (!finite(point)) return false;
    bool inside = false;
    for (std::size_t i = 0; i < count_; ++i) {
        const Point a = vertices_[i];
        const Point b = vertices_[(i + 1) % count_];
        if (onSegment(a, b, point)) return true;

        // The lower endpoint is included and the upper one is excluded.
        if ((a.y > point.y) == (b.y > point.y)) continue;

        // cross(a, b, point) = (b.y - a.y) * (intersection_x - point.x).
        const auto orientation = cross(a, b, point);
        const bool crossesToTheRight = b.y > a.y ? orientation > 0 : orientation < 0;
        if (crossesToTheRight) {
            inside = !inside;
        }
    }
    return inside;
}

bool VertexPolygon::validShape(const Point*) const noexcept {
    return true;
}

void VertexPolygon::print(std::ostream& out) const {
    std::ostringstream line;
    line.imbue(out.getloc());
    line << std::setprecision(std::numeric_limits<double>::max_digits10) << name();
    for (std::size_t i = 0; i < count_; ++i) {
        line << ' ' << vertices_[i].x << ' ' << vertices_[i].y;
    }
    const Point middle = center();
    line << " | center " << middle.x << ' ' << middle.y << " | area " << metric();
    out << line.str();
}

void VertexPolygon::read(std::istream& in) {
    Point points[5]{};
    in >> std::ws;
    const int first = in.peek();
    const bool labelled = first >= 'A' && first <= 'Z';
    if (labelled) {
        std::string type;
        if (!(in >> type) || type != name()) {
            in.setstate(std::ios::failbit);
            return;
        }
    }
    for (std::size_t i = 0; i < count_; ++i) {
        if (!(in >> points[i].x >> points[i].y)) return;
    }
    if (labelled) {
        std::string pipe, center_label, area_label;
        Point ignored;
        double area = 0;
        if (!(in >> pipe >> center_label >> ignored.x >> ignored.y)
            || pipe != "|" || center_label != "center"
            || !(in >> pipe >> area_label >> area) || pipe != "|" || area_label != "area") {
            in.setstate(std::ios::failbit);
            return;
        }
    }
    if (!simplePolygon(points, count_) || !validShape(points)) {
        in.setstate(std::ios::failbit);
        return;
    }
    std::copy_n(points, count_, vertices_);
}

Triangle::Triangle() : Triangle({0, 0}, {1, 0}, {0, 1}) {}

Triangle::Triangle(Point a, Point b, Point c) : VertexPolygon({a, b, c}) {}

bool Triangle::isEquilateral() const noexcept {
    const auto* p = vertices();
    const auto first = distance(p[0], p[1]);
    return std::abs(distance(p[1], p[2]) - first) <= epsilon * first
        && std::abs(distance(p[2], p[0]) - first) <= epsilon * first;
}

const char* Triangle::name() const noexcept { return "Triangle"; }

std::unique_ptr<Polygon> Triangle::clone() const {
    return std::make_unique<Triangle>(*this);
}

Square::Square() : Square({0, 0}, {1, 0}, {1, 1}, {0, 1}) {}

Square::Square(Point a, Point b, Point c, Point d) : VertexPolygon({a, b, c, d}) {
    if (!validShape(vertices())) throw std::invalid_argument("Vertices do not form a square");
}

bool Square::validShape(const Point* p) const noexcept {
    const auto first = distance(p[0], p[1]);
    for (std::size_t i = 0; i < 4; ++i) {
        const Point a = p[i], b = p[(i + 1) % 4], c = p[(i + 2) % 4];
        if (!(std::abs(distance(a, b) - first) <= epsilon * first)
            || !(std::abs(turningCosine(a, b, c)) <= epsilon)) return false;
    }
    return true;
}

double Square::side() const noexcept { return distance(vertices()[0], vertices()[1]); }

const char* Square::name() const noexcept { return "Square"; }

std::unique_ptr<Polygon> Square::clone() const {
    return std::make_unique<Square>(*this);
}

Pentagon::Pentagon() : Pentagon({0, 0}, {2, 0}, {2, 2}, {1, 3}, {0, 2}) {}

Pentagon::Pentagon(Point a, Point b, Point c, Point d, Point e)
    : VertexPolygon({a, b, c, d, e}) {}

bool Pentagon::isRegular() const noexcept {
    const auto* p = vertices();
    const auto edge = distance(p[0], p[1]);
    const auto cosine = turningCosine(p[0], p[1], p[2]);
    const auto turn = cross(p[0], p[1], p[2]);
    if (turn == 0) return false;
    for (std::size_t i = 1; i < 5; ++i) {
        const Point a = p[i], b = p[(i + 1) % 5], c = p[(i + 2) % 5];
        if (!(std::abs(distance(a, b) - edge) <= epsilon * edge)
            || !(std::abs(turningCosine(a, b, c) - cosine) <= epsilon)
            || cross(a, b, c) == 0 || oppositeSigns(turn, cross(a, b, c))) return false;
    }
    return true;
}

const char* Pentagon::name() const noexcept { return "Pentagon"; }

std::unique_ptr<Polygon> Pentagon::clone() const {
    return std::make_unique<Pentagon>(*this);
}

PolygonCollection::PolygonCollection(const PolygonCollection& other) {
    if (other.capacity_ == 0) return;
    data_ = std::make_unique<std::unique_ptr<Polygon>[]>(other.capacity_);
    capacity_ = other.capacity_;
    for (; size_ < other.size_; ++size_) data_[size_] = other.data_[size_]->clone();
}

PolygonCollection::PolygonCollection(PolygonCollection&& other) noexcept {
    swap(other);
}

PolygonCollection& PolygonCollection::operator=(const PolygonCollection& other) {
    if (this != &other) {
        PolygonCollection copy(other);
        swap(copy);
    }
    return *this;
}

PolygonCollection& PolygonCollection::operator=(PolygonCollection&& other) noexcept {
    if (this != &other) {
        PolygonCollection moved(std::move(other));
        swap(moved);
    }
    return *this;
}

void PolygonCollection::swap(PolygonCollection& other) noexcept {
    data_.swap(other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void PolygonCollection::add(std::unique_ptr<Polygon> polygon) {
    if (!polygon) throw std::invalid_argument("Expected a polygon");
    if (size_ == capacity_) {
        const auto capacity = capacity_ == 0 ? 1 : 2 * capacity_;
        auto next = std::make_unique<std::unique_ptr<Polygon>[]>(capacity);
        for (std::size_t i = 0; i < size_; ++i) next[i] = std::move(data_[i]);
        data_ = std::move(next);
        capacity_ = capacity;
    }
    data_[size_++] = std::move(polygon);
}

bool PolygonCollection::remove(std::size_t index) noexcept {
    if (index >= size_) return false;
    for (std::size_t i = index + 1; i < size_; ++i) data_[i - 1] = std::move(data_[i]);
    data_[--size_].reset();
    return true;
}

std::size_t PolygonCollection::size() const noexcept { return size_; }

const Polygon& PolygonCollection::at(std::size_t index) const {
    if (index >= size_) throw std::out_of_range("Polygon index");
    return *data_[index];
}

double PolygonCollection::totalMetric() const noexcept {
    double total = 0;
    for (std::size_t i = 0; i < size_; ++i) total += data_[i]->metric();
    return total;
}
