#include <cmath>
#include <memory>
#include <numbers>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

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

// ---------------------------------------------------------------------------
// Rectangle tests
// ---------------------------------------------------------------------------

TEST(RectangleTest, StandardDimensions) {
    const shapes::Rectangle rect{4.0, 5.0};
    EXPECT_DOUBLE_EQ(rect.area(), 20.0);
    EXPECT_DOUBLE_EQ(rect.perimeter(), 18.0);
    EXPECT_EQ(rect.name(), "Rectangle");
}

TEST(RectangleTest, Square) {
    const shapes::Rectangle square{3.5, 3.5};
    EXPECT_DOUBLE_EQ(square.area(), 12.25);
    EXPECT_DOUBLE_EQ(square.perimeter(), 14.0);
}

TEST(RectangleTest, ZeroWidth) {
    const shapes::Rectangle empty{0.0, 10.0};
    EXPECT_DOUBLE_EQ(empty.area(), 0.0);
    EXPECT_DOUBLE_EQ(empty.perimeter(), 20.0);
}

TEST(RectangleTest, JsonSerialization) {
    const std::string json = shapes::Rectangle{4.0, 5.0}.to_json();
    EXPECT_NE(json.find("\"name\":\"Rectangle\""), std::string::npos);
    EXPECT_NE(json.find("\"area\":20"), std::string::npos);
    EXPECT_NE(json.find("\"perimeter\":18"), std::string::npos);
}

// ---------------------------------------------------------------------------
// Triangle tests
// ---------------------------------------------------------------------------

TEST(TriangleTest, RightTriangle) {
    const shapes::Triangle tri{3.0, 4.0, 5.0};
    EXPECT_TRUE(tri.is_valid());
    EXPECT_DOUBLE_EQ(tri.perimeter(), 12.0);
    EXPECT_NEAR(tri.area(), 6.0, kEps);
    EXPECT_EQ(tri.name(), "Triangle");
}

TEST(TriangleTest, EquilateralTriangle) {
    const shapes::Triangle tri{2.0, 2.0, 2.0};
    EXPECT_TRUE(tri.is_valid());
    EXPECT_NEAR(tri.area(), std::sqrt(3.0), kEps);
}

TEST(TriangleTest, DegenerateTriangleThrows) {
    const shapes::Triangle degenerate{1.0, 2.0, 3.0};
    EXPECT_FALSE(degenerate.is_valid());
    EXPECT_THROW([[maybe_unused]] const double a = degenerate.area(), std::invalid_argument);
}

TEST(TriangleTest, NegativeSideThrows) {
    const shapes::Triangle negative{-3.0, 4.0, 5.0};
    EXPECT_FALSE(negative.is_valid());
    EXPECT_THROW([[maybe_unused]] const double a = negative.area(), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// Circle tests
// ---------------------------------------------------------------------------

TEST(CircleTest, UnitCircle) {
    const shapes::Circle unit{1.0};
    EXPECT_NEAR(unit.area(), std::numbers::pi, kEps);
    EXPECT_NEAR(unit.perimeter(), 2.0 * std::numbers::pi, kEps);
    EXPECT_DOUBLE_EQ(unit.circumference(), unit.perimeter());
    EXPECT_EQ(unit.name(), "Circle");
}

TEST(CircleTest, NonUnitRadius) {
    const shapes::Circle c{2.5};
    EXPECT_NEAR(c.area(), std::numbers::pi * 6.25, kEps);
    EXPECT_NEAR(c.circumference(), 5.0 * std::numbers::pi, kEps);
}

TEST(CircleTest, ZeroRadius) {
    const shapes::Circle zero{0.0};
    EXPECT_DOUBLE_EQ(zero.area(), 0.0);
    EXPECT_DOUBLE_EQ(zero.circumference(), 0.0);
}

// ---------------------------------------------------------------------------
// FigureFactory tests
// ---------------------------------------------------------------------------

TEST(FigureFactoryTest, SpecificFactoryMethods) {
    const auto rect = shapes::FigureFactory::create_rectangle(4.0, 5.0);
    ASSERT_NE(rect, nullptr);
    EXPECT_EQ(rect->name(), "Rectangle");
    EXPECT_DOUBLE_EQ(rect->area(), 20.0);
    EXPECT_DOUBLE_EQ(rect->perimeter(), 18.0);

    const auto tri = shapes::FigureFactory::create_triangle(3.0, 4.0, 5.0);
    ASSERT_NE(tri, nullptr);
    EXPECT_EQ(tri->name(), "Triangle");
    EXPECT_NEAR(tri->area(), 6.0, kEps);
    EXPECT_DOUBLE_EQ(tri->perimeter(), 12.0);

    const auto circle = shapes::FigureFactory::create_circle(2.5);
    ASSERT_NE(circle, nullptr);
    EXPECT_EQ(circle->name(), "Circle");
    EXPECT_NEAR(circle->area(), std::numbers::pi * 6.25, kEps);
    EXPECT_NEAR(circle->perimeter(), 5.0 * std::numbers::pi, kEps);
}

TEST(FigureFactoryTest, PolymorphicCreateByFigureType) {
    std::vector<std::unique_ptr<shapes::Figure>> figures;
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Rectangle, {2.0, 3.0}));
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Triangle, {3.0, 4.0, 5.0}));
    figures.push_back(shapes::FigureFactory::create(shapes::FigureType::Circle, {1.0}));

    EXPECT_DOUBLE_EQ(figures[0]->area(), 6.0);
    EXPECT_NEAR(figures[1]->area(), 6.0, kEps);
    EXPECT_NEAR(figures[2]->area(), std::numbers::pi, kEps);
}

TEST(FigureFactoryTest, InvalidParameterCountsThrow) {
    EXPECT_THROW(
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Rectangle, {4.0}),
        std::invalid_argument
    );
    EXPECT_THROW(
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Triangle, {3.0, 4.0}),
        std::invalid_argument
    );
    EXPECT_THROW(
        [[maybe_unused]] auto f = shapes::FigureFactory::create(shapes::FigureType::Circle, {1.0, 2.0}),
        std::invalid_argument
    );
}

// ---------------------------------------------------------------------------
// Trace tests
// ---------------------------------------------------------------------------

class TraceTest : public ::testing::Test {
protected:
    void SetUp() override {
        prev_stream_ = trace::get_stream();
        prev_enabled_ = trace::is_enabled();
        trace::set_stream(&oss_);
    }

    void TearDown() override {
        trace::set_stream(prev_stream_);
        trace::set_enabled(prev_enabled_);
    }

    std::ostringstream oss_;
    std::ostream* prev_stream_{nullptr};
    bool prev_enabled_{false};
};

TEST_F(TraceTest, EmitsColoredTimestampFileAndLine) {
    trace::set_enabled(true);

    const auto rect = shapes::FigureFactory::create(shapes::FigureType::Rectangle, {4.0, 5.0});
    [[maybe_unused]] const double a = rect->area();

    const std::string output = oss_.str();
    const std::regex pattern(
        "\\x1b\\[33m\\[TRACE\\]\\x1b\\[0m "
        "\\x1b\\[36m\\[\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3}\\]\\x1b\\[0m "
        "\\[\\x1b\\[32mshapes\\.cppm\\x1b\\[0m:\\d+\\] "
    );

    EXPECT_NE(output.find("[TRACE]"), std::string::npos);
    EXPECT_TRUE(std::regex_search(output, pattern));
    EXPECT_NE(output.find("FigureFactory::create"), std::string::npos);
    EXPECT_NE(output.find("create_rectangle"), std::string::npos);
    EXPECT_NE(output.find("Rectangle::area"), std::string::npos);
}

TEST_F(TraceTest, DisabledProducesNoOutput) {
    trace::set_enabled(false);
    const shapes::Rectangle rect{4.0, 5.0};
    [[maybe_unused]] const double p = rect.perimeter();
    EXPECT_TRUE(oss_.str().empty());
}

TEST_F(TraceTest, ConfigureFromArgs) {
    const char* args_none[] = {"Figures2D"};
    EXPECT_FALSE(trace::configure_from_args(1, args_none));
    EXPECT_FALSE(trace::is_enabled());

    const char* args_short[] = {"Figures2D", "-v"};
    EXPECT_TRUE(trace::configure_from_args(2, args_short));
    EXPECT_TRUE(trace::is_enabled());

    const char* args_long[] = {"Figures2D", "--verbose"};
    EXPECT_TRUE(trace::configure_from_args(2, args_long));
    EXPECT_TRUE(trace::is_enabled());

    const char* args_other[] = {"Figures2D", "--quiet"};
    EXPECT_FALSE(trace::configure_from_args(2, args_other));
    EXPECT_FALSE(trace::is_enabled());
}

// ---------------------------------------------------------------------------
// REST API tests
// ---------------------------------------------------------------------------

class RestApiTest : public ::testing::Test {
protected:
    rest::RestApi api_;
};

TEST_F(RestApiTest, HealthEndpoint) {
    const auto resp = api_.handle_request({"GET", "/health", ""});
    EXPECT_EQ(resp.status, 200);
    EXPECT_EQ(resp.body, "{\"status\":\"ok\"}");
}

TEST_F(RestApiTest, ListInitiallyEmpty) {
    const auto resp = api_.handle_request({"GET", "/shapes", ""});
    EXPECT_EQ(resp.status, 200);
    EXPECT_EQ(resp.body, "[]");
}

TEST_F(RestApiTest, CreateAndRetrieveShapes) {
    const auto post_rect = api_.handle_request({
        "POST", "/shapes", R"({"type":"rectangle","width":4,"height":5})"
    });
    EXPECT_EQ(post_rect.status, 201);
    EXPECT_NE(post_rect.body.find("\"id\":1"), std::string::npos);
    EXPECT_NE(post_rect.body.find("\"area\":20"), std::string::npos);
    EXPECT_NE(post_rect.body.find("\"perimeter\":18"), std::string::npos);

    const auto post_tri = api_.handle_request({
        "POST", "/shapes", R"({"type":"triangle","a":3,"b":4,"c":5})"
    });
    EXPECT_EQ(post_tri.status, 201);
    EXPECT_NE(post_tri.body.find("\"id\":2"), std::string::npos);
    EXPECT_NE(post_tri.body.find("\"area\":6"), std::string::npos);

    const auto post_circle = api_.handle_request({
        "POST", "/shapes", R"({"type":"circle","radius":2.5})"
    });
    EXPECT_EQ(post_circle.status, 201);
    EXPECT_NE(post_circle.body.find("\"id\":3"), std::string::npos);
    EXPECT_NE(post_circle.body.find("\"name\":\"Circle\""), std::string::npos);

    const auto get_one = api_.handle_request({"GET", "/shapes/1", ""});
    EXPECT_EQ(get_one.status, 200);
    EXPECT_NE(get_one.body.find("\"name\":\"Rectangle\""), std::string::npos);

    const auto list_all = api_.handle_request({"GET", "/shapes", ""});
    EXPECT_EQ(list_all.status, 200);
    EXPECT_NE(list_all.body.find("\"id\":1"), std::string::npos);
    EXPECT_NE(list_all.body.find("\"id\":2"), std::string::npos);
    EXPECT_NE(list_all.body.find("\"id\":3"), std::string::npos);
}

TEST_F(RestApiTest, StatelessCalculateEndpoint) {
    const auto calc = api_.handle_request({
        "POST", "/shapes/calculate", R"({"type":"triangle","a":3,"b":4,"c":5})"
    });
    EXPECT_EQ(calc.status, 200);
    EXPECT_NE(calc.body.find("\"area\":6"), std::string::npos);

    // Ensure stateless calculate did not persist into /shapes
    const auto list = api_.handle_request({"GET", "/shapes", ""});
    EXPECT_EQ(list.body, "[]");
}

TEST_F(RestApiTest, DeleteShape) {
    const auto created = api_.handle_request({
        "POST", "/shapes", R"({"type":"circle","radius":1})"
    });
    ASSERT_EQ(created.status, 201);

    const auto del = api_.handle_request({"DELETE", "/shapes/1", ""});
    EXPECT_EQ(del.status, 200);
    EXPECT_NE(del.body.find("\"deleted\":true"), std::string::npos);

    const auto get_deleted = api_.handle_request({"GET", "/shapes/1", ""});
    EXPECT_EQ(get_deleted.status, 404);
}

TEST_F(RestApiTest, InvalidPayloadsReturn400) {
    const auto bad_tri = api_.handle_request({
        "POST", "/shapes", R"({"type":"triangle","a":1,"b":2,"c":3})"
    });
    EXPECT_EQ(bad_tri.status, 400);

    const auto bad_type = api_.handle_request({
        "POST", "/shapes", R"({"type":"hexagon","side":4})"
    });
    EXPECT_EQ(bad_type.status, 400);
}

TEST_F(RestApiTest, UnknownEndpointReturns404) {
    const auto not_found = api_.handle_request({"GET", "/unknown", ""});
    EXPECT_EQ(not_found.status, 404);
}

TEST_F(RestApiTest, ParseRawHttpRequest) {
    const auto parsed = rest::parse_http_request(
        "POST /shapes HTTP/1.1\r\nHost: localhost\r\nContent-Length: 29\r\n\r\n{\"type\":\"circle\",\"radius\":1}"
    );
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(parsed->method, "POST");
    EXPECT_EQ(parsed->path, "/shapes");
    EXPECT_EQ(parsed->body, "{\"type\":\"circle\",\"radius\":1}");
}

} // namespace
