# Figures2D — C++23 Modules Shapes REST API

**Figures2D** is a modern **C++23** application built with C++20/23 modules (`import` / `export`) and CMake (`FILE_SET CXX_MODULES`). It models 2D geometric shapes behind a polymorphic `Figure` hierarchy and `FigureFactory`, exposes them over an embedded **HTTP/1.1 JSON REST API**, and includes colored runtime function-call tracing and automated build-time unit tests.

---

## Architecture & Modules

| Target / Path | Responsibility |
| --- | --- |
| `libs::shapes` (`libs/shapes/shapes.cppm`) | Abstract `shapes::Figure` base class, concrete `Rectangle`, `Triangle`, and `Circle` shapes (`constexpr` area/perimeter, Heron's formula validation, JSON serialization), and `shapes::FigureFactory`. |
| `libs::trace` (`libs/trace/trace.cppm`) | Runtime function-call tracer using C++23 `if !consteval` and `std::source_location`. Prints yellow `[TRACE]`, cyan millisecond timestamp, green `[file:line]`, and function signature when enabled. |
| `libs::rest_api` (`libs/rest_api/rest_api.cppm`, `rest_api.cpp`) | Lightweight JSON parser, HTTP/1.1 request/response serialization, in-memory `rest::RestApi` router, and `rest::HttpServer` bound to `127.0.0.1` (Winsock2 on Windows, POSIX sockets elsewhere). |
| `Figures2D` (`Figures2D/main.cpp`) | CLI entry point parsing `--port`/`-p` and `--verbose`/`-v` and launching `rest::HttpServer`. |
| `shapes_tests` (`tests/shapes_test.cpp`) | Compile-time (`static_assert`) and runtime unit tests covering shapes, factory, tracing, CLI flags, and REST API endpoints. |

---

## REST API Endpoints

| Method | Endpoint | Description |
| --- | --- | --- |
| `GET` | `/health` | Health check (`{"status":"ok"}`). |
| `GET` | `/shapes` | Lists all stored shapes as a JSON array. |
| `POST` | `/shapes` | Creates and stores a shape (`rectangle`, `triangle`, or `circle`), returning `201 Created` with its `id`, dimensions, `area`, and `perimeter`. |
| `GET` | `/shapes/{id}` | Retrieves a single stored shape by ID (`404` if not found). |
| `DELETE` | `/shapes/{id}` | Deletes a stored shape by ID (`404` if not found). |
| `POST` | `/shapes/calculate` | Statelessly computes `area` and `perimeter` without storing the shape. |

### Example Payloads
- **Rectangle:** `{"type":"rectangle","width":4,"height":5}`
- **Triangle:** `{"type":"triangle","a":3,"b":4,"c":5}`
- **Circle:** `{"type":"circle","radius":2.5}`

---

## Building, Running & Testing

### Configure & Build (runs unit tests automatically)
```powershell
cmake -B build
cmake --build build
```

Disable or re-enable tests at configure time with `-DBUILD_TESTING=OFF` / `-DBUILD_TESTING=ON`, or run tests directly:
```powershell
ctest --test-dir build --output-on-failure
```

### Run the REST Server
```powershell
# Default port 8080, tracing disabled
.\build\Figures2D\Figures2D.exe

# Custom port with verbose colored tracing enabled
.\build\Figures2D\Figures2D.exe --port 8080 --verbose
```

### Example PowerShell Requests
```powershell
Invoke-RestMethod -Method Post -Uri http://127.0.0.1:8080/shapes `
  -ContentType 'application/json' `
  -Body '{"type":"circle","radius":2.5}'

Invoke-RestMethod -Uri http://127.0.0.1:8080/shapes
```
