#pragma once

#include <cstddef>
#include <initializer_list>
#include <iosfwd>
#include <memory>

struct Point {
    double x = 0;
    double y = 0;
};

class Polygon {
public:
    virtual ~Polygon() = default;
    virtual double metric() const noexcept = 0;
    virtual Point center() const noexcept = 0;
    virtual bool containsPoint(Point point) const noexcept = 0;
    virtual std::unique_ptr<Polygon> clone() const = 0;

    explicit operator double() const noexcept;
    bool operator==(const Polygon& other) const noexcept;

    friend std::ostream& operator<<(std::ostream& out, const Polygon& polygon);
    friend std::istream& operator>>(std::istream& in, Polygon& polygon);

protected:
    virtual void print(std::ostream& out) const = 0;
    virtual void read(std::istream& in) = 0;
};

class VertexPolygon : public Polygon {
public:
    double metric() const noexcept override;
    Point center() const noexcept override;
    bool containsPoint(Point point) const noexcept override;

protected:
    explicit VertexPolygon(std::initializer_list<Point> points);
    VertexPolygon(const VertexPolygon&) = default;
    VertexPolygon& operator=(const VertexPolygon&) = default;
    const Point* vertices() const noexcept;
    static constexpr double epsilon = 1e-6;

private:
    virtual const char* name() const noexcept = 0;
    virtual bool validShape(const Point* points) const noexcept;
    void print(std::ostream& out) const override;
    void read(std::istream& in) override;

    Point vertices_[5]{};
    std::size_t count_;
};

class Triangle final : public VertexPolygon {
public:
    Triangle();
    Triangle(Point a, Point b, Point c);
    bool isEquilateral() const noexcept;
    std::unique_ptr<Polygon> clone() const override;

private:
    const char* name() const noexcept override;
};

class Square final : public VertexPolygon {
public:
    Square();
    Square(Point a, Point b, Point c, Point d);
    double side() const noexcept;
    std::unique_ptr<Polygon> clone() const override;

private:
    const char* name() const noexcept override;
    bool validShape(const Point* points) const noexcept override;
};

class Pentagon final : public VertexPolygon {
public:
    Pentagon();
    Pentagon(Point a, Point b, Point c, Point d, Point e);
    bool isRegular() const noexcept;
    std::unique_ptr<Polygon> clone() const override;

private:
    const char* name() const noexcept override;
};

class PolygonCollection {
public:
    PolygonCollection() noexcept = default;
    PolygonCollection(const PolygonCollection& other);
    PolygonCollection(PolygonCollection&& other) noexcept;
    PolygonCollection& operator=(const PolygonCollection& other);
    PolygonCollection& operator=(PolygonCollection&& other) noexcept;
    ~PolygonCollection() = default;

    void add(std::unique_ptr<Polygon> polygon);
    bool remove(std::size_t index) noexcept;
    std::size_t size() const noexcept;
    const Polygon& at(std::size_t index) const;
    double totalMetric() const noexcept;

private:
    void swap(PolygonCollection& other) noexcept;

    std::unique_ptr<std::unique_ptr<Polygon>[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
