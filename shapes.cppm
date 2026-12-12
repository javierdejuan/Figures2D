/// @file shapes.cppm
/// @brief Geometric shapes module providing the abstract `Figure` hierarchy,
///        concrete shapes (`Rectangle`, `Triangle`, `Circle`), JSON serialization,
///        and `FigureFactory`.

module;

#include <cmath>
#include <iomanip>
#include <initializer_list>
#include <memory>
#include <numbers>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

export module shapes;

import trace;

export namespace shapes {

/// @brief Abstract base class representing a 2D geometric figure.
class Figure {
public:
    /// @brief Virtual destructor for safe polymorphic deletion.
    constexpr virtual ~Figure() = default;

    /// @brief Computes the area of the figure.
    /// @return Area in square units.
    /// @throws std::invalid_argument If the figure's geometry is invalid (e.g., invalid triangle).
    constexpr virtual double area() const = 0;

    /// @brief Computes the perimeter of the figure.
    /// @return Perimeter length.
    constexpr virtual double perimeter() const = 0;

    /// @brief Returns the human-readable type name of the figure.
    /// @return Static string view such as `"Rectangle"`, `"Triangle"`, or `"Circle"`.
    constexpr virtual std::string_view name() const noexcept = 0;

    /// @brief Serializes the figure's dimensions and computed properties to a JSON object string.
    /// @return JSON representation of the figure.
    /// @throws std::invalid_argument If the figure's geometry is invalid.
    virtual std::string to_json() const = 0;
};

/// @brief Axis-aligned rectangle defined by `width` and `height`.
struct Rectangle : Figure {
    double width{};   ///< Rectangle width.
    double height{};  ///< Rectangle height.

    /// @brief Constructs a rectangle with the given dimensions.
    /// @param w Rectangle width (defaults to `0.0`).
    /// @param h Rectangle height (defaults to `0.0`).
    constexpr Rectangle(double w = 0.0, double h = 0.0) noexcept
        : width(w), height(h) {
        trace::log_call();
    }

    /// @copydoc Figure::area
    constexpr double area() const noexcept override {
        trace::log_call();
        return width * height;
    }

    /// @copydoc Figure::perimeter
    constexpr double perimeter() const noexcept override {
        trace::log_call();
        return 2.0 * (width + height);
    }

    /// @copydoc Figure::name
    constexpr std::string_view name() const noexcept override {
        trace::log_call();
        return "Rectangle";
    }

    /// @copydoc Figure::to_json
    std::string to_json() const override {
        trace::log_call();
        std::ostringstream oss;
        oss << std::setprecision(12)
            << "{\"name\":\"Rectangle\""
            << ",\"width\":" << width
            << ",\"height\":" << height
            << ",\"area\":" << area()
            << ",\"perimeter\":" << perimeter()
            << '}';
        return oss.str();
    }
};

/// @brief Triangle defined by its three side lengths `a`, `b`, and `c`.
struct Triangle : Figure {
    double a{};  ///< Length of side a.
    double b{};  ///< Length of side b.
    double c{};  ///< Length of side c.

    /// @brief Constructs a triangle with the given side lengths.
    /// @param side_a Length of side a.
    /// @param side_b Length of side b.
    /// @param side_c Length of side c.
    constexpr Triangle(double side_a = 0.0, double side_b = 0.0, double side_c = 0.0) noexcept
        : a(side_a), b(side_b), c(side_c) {
        trace::log_call();
    }

    /// @brief Checks whether the side lengths satisfy the triangle inequality and are positive.
    /// @return `true` if the sides form a valid non-degenerate triangle, `false` otherwise.
    constexpr bool is_valid() const noexcept {
        trace::log_call();
        return a > 0.0 && b > 0.0 && c > 0.0
            && (a + b > c) && (a + c > b) && (b + c > a);
    }

    /// @copydoc Figure::perimeter
    constexpr double perimeter() const noexcept override {
        trace::log_call();
        return a + b + c;
    }

    /// @brief Computes the area using Heron's formula.
    /// @return Triangle area in square units.
    /// @throws std::invalid_argument If `is_valid()` is `false`.
    double area() const override {
        trace::log_call();
        if (!is_valid()) {
            throw std::invalid_argument("Invalid triangle side lengths");
        }
        const double s = perimeter() / 2.0;
        return std::sqrt(s * (s - a) * (s - b) * (s - c));
    }

    /// @copydoc Figure::name
    constexpr std::string_view name() const noexcept override {
        trace::log_call();
        return "Triangle";
    }

    /// @copydoc Figure::to_json
    std::string to_json() const override {
        trace::log_call();
        const double tri_area = area();
        std::ostringstream oss;
        oss << std::setprecision(12)
            << "{\"name\":\"Triangle\""
            << ",\"a\":" << a
            << ",\"b\":" << b
            << ",\"c\":" << c
            << ",\"area\":" << tri_area
            << ",\"perimeter\":" << perimeter()
            << '}';
        return oss.str();
    }
};

/// @brief Circle defined by its `radius`.
struct Circle : Figure {
    double radius{};  ///< Circle radius.

    /// @brief Constructs a circle with the given radius.
    /// @param r Circle radius (defaults to `0.0`).
    constexpr explicit Circle(double r = 0.0) noexcept
        : radius(r) {
        trace::log_call();
    }

    /// @copydoc Figure::area
    constexpr double area() const noexcept override {
        trace::log_call();
        return std::numbers::pi * radius * radius;
    }

    /// @copydoc Figure::perimeter
    constexpr double perimeter() const noexcept override {
        trace::log_call();
        return 2.0 * std::numbers::pi * radius;
    }

    /// @brief Alias for `perimeter()` returning the circle's circumference.
    /// @return Circumference (`2 * pi * radius`).
    constexpr double circumference() const noexcept {
        trace::log_call();
        return perimeter();
    }

    /// @copydoc Figure::name
    constexpr std::string_view name() const noexcept override {
        trace::log_call();
        return "Circle";
    }

    /// @copydoc Figure::to_json
    std::string to_json() const override {
        trace::log_call();
        std::ostringstream oss;
        oss << std::setprecision(12)
            << "{\"name\":\"Circle\""
            << ",\"radius\":" << radius
            << ",\"area\":" << area()
            << ",\"perimeter\":" << perimeter()
            << '}';
        return oss.str();
    }
};

/// @brief Supported figure types for `FigureFactory::create()`.
enum class FigureType {
    Rectangle,  ///< 2 parameters: `{width, height}`.
    Triangle,   ///< 3 parameters: `{a, b, c}`.
    Circle,     ///< 1 parameter: `{radius}`.
};

/// @brief Stateless factory for constructing polymorphic `Figure` instances.
class FigureFactory {
public:
    /// @brief Creates a `Rectangle` as a `std::unique_ptr<Figure>`.
    /// @param width Rectangle width.
    /// @param height Rectangle height.
    /// @return Owning pointer to the created `Rectangle`.
    static std::unique_ptr<Figure> create_rectangle(double width, double height) {
        trace::log_call();
        return std::make_unique<Rectangle>(width, height);
    }

    /// @brief Creates a `Triangle` as a `std::unique_ptr<Figure>`.
    /// @param a Length of side a.
    /// @param b Length of side b.
    /// @param c Length of side c.
    /// @return Owning pointer to the created `Triangle`.
    static std::unique_ptr<Figure> create_triangle(double a, double b, double c) {
        trace::log_call();
        return std::make_unique<Triangle>(a, b, c);
    }

    /// @brief Creates a `Circle` as a `std::unique_ptr<Figure>`.
    /// @param radius Circle radius.
    /// @return Owning pointer to the created `Circle`.
    static std::unique_ptr<Figure> create_circle(double radius) {
        trace::log_call();
        return std::make_unique<Circle>(radius);
    }

    /// @brief Creates a figure by runtime `FigureType` and parameter span.
    /// @param type Desired shape type.
    /// @param params Dimensions matching the shape type (2 for Rectangle, 3 for Triangle, 1 for Circle).
    /// @return Owning pointer to the created `Figure`.
    /// @throws std::invalid_argument If `params.size()` does not match `type` or `type` is unknown.
    static std::unique_ptr<Figure> create(FigureType type, std::span<const double> params) {
        trace::log_call();
        switch (type) {
            case FigureType::Rectangle:
                if (params.size() != 2) {
                    throw std::invalid_argument("Rectangle requires 2 parameters: width, height");
                }
                return create_rectangle(params[0], params[1]);
            case FigureType::Triangle:
                if (params.size() != 3) {
                    throw std::invalid_argument("Triangle requires 3 parameters: a, b, c");
                }
                return create_triangle(params[0], params[1], params[2]);
            case FigureType::Circle:
                if (params.size() != 1) {
                    throw std::invalid_argument("Circle requires 1 parameter: radius");
                }
                return create_circle(params[0]);
        }
        throw std::invalid_argument("Unknown FigureType");
    }

    /// @brief Convenience overload accepting a braced `std::initializer_list<double>`.
    /// @param type Desired shape type.
    /// @param params Braced list of dimensions.
    /// @return Owning pointer to the created `Figure`.
    /// @throws std::invalid_argument If the parameter count does not match `type`.
    static std::unique_ptr<Figure> create(FigureType type, std::initializer_list<double> params) {
        trace::log_call();
        return create(type, std::span<const double>{params.begin(), params.size()});
    }
};

} // namespace shapes
