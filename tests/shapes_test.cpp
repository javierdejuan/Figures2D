#include <cmath>
#include <iostream>
#include <memory>
#include <numbers>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

import rest_api;
import shapes;
import trace;

namespace {

constexpr double kEps = 1e-9;

constexpr bool approx_equal(double a, double b, double eps = kEps) noexcept {
    const double diff = a - b;
    return (diff < 0.0 ? -diff : diff) <= eps;
}

// Compile-time checks for abstract base class and constexpr operations
static_assert(std::is_abstract_v<shapes::Figure>);
static_assert(std::is_base_of_v<shapes::Figure, shapes::Rectangle>);
static_assert(std::is_base_of_v<shapes::Figure, shapes::Triangle>);
static_assert(std::is_base_of_v<shapes::Figure, shapes::Circle>);

static_assert(shapes::Rectangle{4.0, 5.0}.area() == 20.0);
static_assert(shapes::Rectangle{4.0, 5.0}.perimeter() == 18.0);
static_assert(shapes::Rectangle{4.0, 5.0}.name() == "Rectangle");
static_assert(shapes::Rectangle{0.0, 5.0}.area() == 0.0);

static_assert(shapes::Triangle{3.0, 4.0, 5.0}.is_valid());
static_assert(shapes::Triangle{3.0, 4.0, 5.0}.perimeter() == 12.0);
static_assert(shapes::Triangle{3.0, 4.0, 5.0}.name() == "Triangle");
static_assert(!shapes::Triangle{1.0, 2.0, 3.0}.is_valid());
static_assert(!shapes::Triangle{-1.0, 2.0, 2.0}.is_valid());
static_assert(!shapes::Triangle{0.0, 2.0, 2.0}.is_valid());

static_assert(approx_equal(shapes::Circle{1.0}.area(), std::numbers::pi));
static_assert(approx_equal(shapes::Circle{1.0}.perimeter(), 2.0 * std::numbers::pi));
static_assert(shapes::Circle{2.5}.perimeter() == shapes::Circle{2.5}.circumference());
static_assert(shapes::Circle{1.0}.name() == "Circle");

int failures = 0;

void expect(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
}

template <typename Fn>
void expect_invalid_arg(Fn&& fn, std::string_view message) {
    bool threw = false;
    try {
        fn();
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    expect(threw, message);
}

void test_rectangle() {
    const shapes::Rectangle rect{4.0, 5.0};
    expect(approx_equal(rect.area(), 20.0), "Rectangle(4, 5) area == 20");
    expect(approx_equal(rect.perimeter(), 18.0), "Rectangle(4, 5) perimeter == 18");
    expect(rect.name() == "Rectangle", "Rectangle name");

    const shapes::Rectangle square{3.5, 3.5};
    expect(approx_equal(square.area(), 12.25), "Rectangle(3.5, 3.5) area == 12.25");
    expect(approx_equal(square.perimeter(), 14.0), "Rectangle(3.5, 3.5) perimeter == 14");

    const shapes::Rectangle empty{0.0, 10.0};
    expect(approx_equal(empty.area(), 0.0), "Rectangle(0, 10) area == 0");
    expect(approx_equal(empty.perimeter(), 20.0), "Rectangle(0, 10) perimeter == 20");
}

void test_triangle() {
    const shapes::Triangle right_tri{3.0, 4.0, 5.0};
    expect(right_tri.is_valid(), "Triangle(3, 4, 5) is valid");
    expect(approx_equal(right_tri.perimeter(), 12.0), "Triangle(3, 4, 5) perimeter == 12");
    expect(approx_equal(right_tri.area(), 6.0), "Triangle(3, 4, 5) area == 6");
    expect(right_tri.name() == "Triangle", "Triangle name");

    const shapes::Triangle equilateral{2.0, 2.0, 2.0};
    expect(equilateral.is_valid(), "Triangle(2, 2, 2) is valid");
    expect(approx_equal(equilateral.area(), std::sqrt(3.0)), "Triangle(2, 2, 2) area == sqrt(3)");

    const shapes::Triangle degenerate{1.0, 2.0, 3.0};
    expect(!degenerate.is_valid(), "Triangle(1, 2, 3) is invalid");
    expect_invalid_arg([&] { [[maybe_unused]] const double a = degenerate.area(); },
                       "Invalid triangle area() throws std::invalid_argument");

    const shapes::Triangle negative{-3.0, 4.0, 5.0};
    expect(!negative.is_valid(), "Triangle(-3, 4, 5) is invalid");
    expect_invalid_arg([&] { [[maybe_unused]] const double a = negative.area(); },
                       "Negative-side triangle area() throws std::invalid_argument");
}

void test_circle() {
    const shapes::Circle unit{1.0};
    expect(approx_equal(unit.area(), std::numbers::pi), "Circle(1) area == pi");
    expect(approx_equal(unit.perimeter(), 2.0 * std::numbers::pi), "Circle(1) perimeter == 2*pi");
    expect(approx_equal(unit.circumference(), unit.perimeter()), "Circle(1) circumference == perimeter");
    expect(unit.name() == "Circle", "Circle name");

    const shapes::Circle c{2.5};
    expect(approx_equal(c.area(), std::numbers::pi * 6.25), "Circle(2.5) area == 6.25*pi");
    expect(approx_equal(c.circumference(), 5.0 * std::numbers::pi), "Circle(2.5) circumference == 5*pi");

    const shapes::Circle zero{0.0};
    expect(approx_equal(zero.area(), 0.0), "Circle(0) area == 0");
    expect(approx_equal(zero.circumference(), 0.0), "Circle(0) circumference == 0");
}

void test_factory() {
    // Specific factory methods
    const auto rect = shapes::FigureFactory::create_rectangle(4.0, 5.0);
    expect(rect != nullptr, "Factory creates non-null Rectangle");
    expect(rect->name() == "Rectangle", "Factory Rectangle name");
    expect(approx_equal(rect->area(), 20.0), "Factory Rectangle area == 20");
    expect(approx_equal(rect->perimeter(), 18.0), "Factory Rectangle perimeter == 18");

    const auto tri = shapes::FigureFactory::create_triangle(3.0, 4.0, 5.0);
    expect(tri != nullptr, "Factory creates non-null Triangle");
    expect(tri->name() == "Triangle", "Factory Triangle name");
    expect(approx_equal(tri->area(), 6.0), "Factory Triangle area == 6");
    expect(approx_equal(tri->perimeter(), 12.0), "Factory Triangle perimeter == 12");

    const auto circle = shapes::FigureFactory::create_circle(2.5);
    expect(circle != nullptr, "Factory creates non-null Circle");
    expect(circle->name() == "Circle", "Factory Circle name");
    expect(approx_equal(circle->area(), std::numbers::pi * 6.25), "Factory Circle area == 6.25*pi");
    expect(approx_equal(circle->perimeter(), 5.0 * std::numbers::pi), "Factory Circle perimeter == 5*pi");

    // Generic FigureType factory + polymorphic container
    std::vector<std::unique_ptr<shapes::Figure>> figures;
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Rectangle, {2.0, 3.0}));
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Triangle, {3.0, 4.0, 5.0}));
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Circle, {1.0}));

    expect(approx_equal(figures[0]->area(), 6.0), "Polymorphic Rectangle area == 6");
    expect(approx_equal(figures[1]->area(), 6.0), "Polymorphic Triangle area == 6");
    expect(approx_equal(figures[2]->area(), std::numbers::pi), "Polymorphic Circle area == pi");

    // Invalid parameter counts
    expect_invalid_arg([] {
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Rectangle, {4.0});
    }, "Factory Rectangle with 1 param throws std::invalid_argument");

    expect_invalid_arg([] {
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Triangle, {3.0, 4.0});
    }, "Factory Triangle with 2 params throws std::invalid_argument");

    expect_invalid_arg([] {
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Circle, {1.0, 2.0});
    }, "Factory Circle with 2 params throws std::invalid_argument");
}

void test_tracing() {
    std::ostringstream oss;
    auto* prev_stream = trace::get_stream();
    const bool prev_enabled = trace::is_enabled();

    trace::set_stream(&oss);
    trace::set_enabled(true);

    const auto rect = shapes::FigureFactory::create(shapes::FigureType::Rectangle, {4.0, 5.0});
    [[maybe_unused]] const double a = rect->area();

    const std::string output = oss.str();
    const std::regex trace_ts_pattern(
        "\\x1b\\[33m\\[TRACE\\]\\x1b\\[0m \\x1b\\[36m\\[\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3}\\]\\x1b\\[0m \\[\\x1b\\[32mshapes\\.cppm\\x1b\\[0m:\\d+\\] "
    );
    expect(output.find("[TRACE]") != std::string::npos, "Trace emits [TRACE] prefix");
    expect(std::regex_search(output, trace_ts_pattern),
           "Trace emits yellow [TRACE], cyan millisecond timestamp, and green filename");
    expect(output.find("FigureFactory::create") != std::string::npos, "Trace records FigureFactory::create");
    expect(output.find("create_rectangle") != std::string::npos, "Trace records create_rectangle");
    expect(output.find("Rectangle::area") != std::string::npos, "Trace records Rectangle::area");

    oss.str("");
    oss.clear();
    trace::set_enabled(false);
    [[maybe_unused]] const double p = rect->perimeter();
    expect(oss.str().empty(), "Trace produces no output when disabled");

    // Command-line option parsing (-v / --verbose)
    const char* args_none[] = {"Figures2D"};
    expect(!trace::configure_from_args(1, args_none), "No flags disables tracing");
    expect(!trace::is_enabled(), "Tracing disabled without flags");

    const char* args_short[] = {"Figures2D", "-v"};
    expect(trace::configure_from_args(2, args_short), "-v enables tracing");
    expect(trace::is_enabled(), "Tracing enabled with -v");

    const char* args_long[] = {"Figures2D", "--verbose"};
    expect(trace::configure_from_args(2, args_long), "--verbose enables tracing");
    expect(trace::is_enabled(), "Tracing enabled with --verbose");

    const char* args_other[] = {"Figures2D", "--quiet"};
    expect(!trace::configure_from_args(2, args_other), "Unrelated flag disables tracing");
    expect(!trace::is_enabled(), "Tracing disabled with unrelated flag");

    trace::set_stream(prev_stream);
    trace::set_enabled(prev_enabled);
}

void test_rest_api() {
    rest::RestApi api;

    // Health check
    const auto health = api.handle_request({"GET", "/health", ""});
    expect(health.status == 200, "GET /health returns 200");
    expect(health.body == "{\"status\":\"ok\"}", "GET /health body");

    // Empty list initially
    const auto empty_list = api.handle_request({"GET", "/shapes", ""});
    expect(empty_list.status == 200, "GET /shapes returns 200");
    expect(empty_list.body == "[]", "GET /shapes initially empty");

    // Create rectangle
    const auto post_rect = api.handle_request({
        "POST", "/shapes", R"({"type":"rectangle","width":4,"height":5})"
    });
    expect(post_rect.status == 201, "POST /shapes rectangle returns 201");
    expect(post_rect.body.find("\"id\":1") != std::string::npos, "Rectangle gets id 1");
    expect(post_rect.body.find("\"area\":20") != std::string::npos, "Rectangle JSON area == 20");
    expect(post_rect.body.find("\"perimeter\":18") != std::string::npos, "Rectangle JSON perimeter == 18");

    // Create triangle
    const auto post_tri = api.handle_request({
        "POST", "/shapes", R"({"type":"triangle","a":3,"b":4,"c":5})"
    });
    expect(post_tri.status == 201, "POST /shapes triangle returns 201");
    expect(post_tri.body.find("\"id\":2") != std::string::npos, "Triangle gets id 2");
    expect(post_tri.body.find("\"area\":6") != std::string::npos, "Triangle JSON area == 6");

    // Create circle
    const auto post_circle = api.handle_request({
        "POST", "/shapes", R"({"type":"circle","radius":2.5})"
    });
    expect(post_circle.status == 201, "POST /shapes circle returns 201");
    expect(post_circle.body.find("\"id\":3") != std::string::npos, "Circle gets id 3");
    expect(post_circle.body.find("\"name\":\"Circle\"") != std::string::npos, "Circle JSON name");

    // Get by id
    const auto get_one = api.handle_request({"GET", "/shapes/1", ""});
    expect(get_one.status == 200, "GET /shapes/1 returns 200");
    expect(get_one.body.find("\"name\":\"Rectangle\"") != std::string::npos, "GET /shapes/1 returns Rectangle");

    // List all
    const auto list_all = api.handle_request({"GET", "/shapes", ""});
    expect(list_all.status == 200, "GET /shapes returns 200");
    expect(list_all.body.find("\"id\":1") != std::string::npos &&
           list_all.body.find("\"id\":2") != std::string::npos &&
           list_all.body.find("\"id\":3") != std::string::npos,
           "GET /shapes contains all 3 shapes");

    // Stateless calculate endpoint
    const auto calc = api.handle_request({
        "POST", "/shapes/calculate", R"({"type":"triangle","a":3,"b":4,"c":5})"
    });
    expect(calc.status == 200, "POST /shapes/calculate returns 200");
    expect(calc.body.find("\"area\":6") != std::string::npos, "Calculate triangle area == 6");

    // Delete shape
    const auto del = api.handle_request({"DELETE", "/shapes/2", ""});
    expect(del.status == 200, "DELETE /shapes/2 returns 200");
    const auto get_deleted = api.handle_request({"GET", "/shapes/2", ""});
    expect(get_deleted.status == 404, "GET deleted shape returns 404");

    // Error handling: invalid triangle, unknown type, missing fields, unknown route
    const auto bad_tri = api.handle_request({
        "POST", "/shapes", R"({"type":"triangle","a":1,"b":2,"c":3})"
    });
    expect(bad_tri.status == 400, "Invalid triangle returns 400");

    const auto bad_type = api.handle_request({
        "POST", "/shapes", R"({"type":"hexagon","side":4})"
    });
    expect(bad_type.status == 400, "Unsupported shape type returns 400");

    const auto not_found = api.handle_request({"GET", "/unknown", ""});
    expect(not_found.status == 404, "Unknown endpoint returns 404");

    // Raw HTTP request parsing
    const auto parsed = rest::parse_http_request(
        "POST /shapes HTTP/1.1\r\nHost: localhost\r\nContent-Length: 29\r\n\r\n{\"type\":\"circle\",\"radius\":1}"
    );
    expect(parsed.has_value(), "parse_http_request succeeds");
    expect(parsed->method == "POST" && parsed->path == "/shapes", "Parsed method and path");
    expect(parsed->body == "{\"type\":\"circle\",\"radius\":1}", "Parsed body");
}

} // namespace

int main() {
    test_rectangle();
    test_triangle();
    test_circle();
    test_factory();
    test_tracing();
    test_rest_api();

    if (failures == 0) {
        std::cout << "All shapes unit tests passed.\n";
        return 0;
    }

    std::cerr << failures << " test(s) failed.\n";
    return 1;
}
