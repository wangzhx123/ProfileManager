# ProfileManager - Clean & Modern

A clean, modern C++17 framework for declarative configuration management.

## Features

- **Simple syntax**: `REGISTER_PROFILE(type, name, default, [validator])`
- **Template specialization**: Clean extensibility for custom types
- **CRTP design**: Multiple instances with runtime naming
- **Zero manual registration**: Automatic profile registration
- **Thread-safe**: Concurrent access protection
- **Type validation**: Lambda-based validation callbacks

## Quick Start

```cpp
#include "src/profile_manager.h"
using namespace holyhigh;

class MyService : public ProfileConfigured<MyService> {
public:
    MyService(const std::string& name) : name_(name) {}
    std::string GetName() const { return name_; }

private:
    std::string name_;
    
    // Simple profiles
    REGISTER_PROFILE(bool, enabled, false);
    REGISTER_PROFILE(int, port, 8080);
    
    // With validation
    REGISTER_PROFILE(int, workers, 4, [this](int& val) -> bool {
        return val >= 1 && val <= 16;
    });
};

int main() {
    MyService web("web_server");
    
    // Set configuration
    GetProfileManager().SetProfile("web_server.port", "3000");
    GetProfileManager().SetProfile("web_server.workers", "8");
    
    // Access values
    std::cout << "Port: " << web.port.get() << std::endl;  // 3000
    
    return 0;
}
```

## Custom Types

Define template specialization for custom types:

```cpp
struct DatabaseConfig {
    std::string host = "localhost";
    int port = 5432;
    std::string serialize() const { return host + ":" + std::to_string(port); }
};

template<>
struct holyhigh::deserialize_profile<DatabaseConfig> {
    static std::string serialize(const DatabaseConfig& config) {
        return config.serialize();
    }
    
    static bool deserialize(const std::string& str, DatabaseConfig& config) {
        size_t colon = str.find(':');
        if (colon != std::string::npos) {
            config.host = str.substr(0, colon);
            config.port = std::stoi(str.substr(colon + 1));
            return true;
        }
        return false;
    }
};
```

## Build & Run

```bash
# Use the build script
./build_and_run.sh          # Build and run everything
./build_and_run.sh demo     # Run demo only  
./build_and_run.sh test     # Run tests only
./build_and_run.sh clean    # Clean build artifacts

# Or build manually
g++ -std=c++17 -I./src -o demo examples/demo.cpp && ./demo
```

## Documentation

- **[TUTORIAL.md](TUTORIAL.md)** - Complete usage guide and best practices
- **[examples/demo.cpp](examples/demo.cpp)** - Working examples
- **[tests/test_profile_manager.cpp](tests/test_profile_manager.cpp)** - Comprehensive tests

## Why ProfileConfigured Base Template?

The `ProfileConfigured<DerivedService>` CRTP base class provides:

1. **Type Safety** - Compile-time type resolution with runtime naming
2. **Multiple Instances** - Same class, different configuration namespaces  
3. **Automatic Registration** - Member initialization triggers registration
4. **Template Resolution** - Resolves `GetName()` at compile time
5. **Registration Magic** - Provides the `AutoRegisterField` template

## Architecture

- **Clean template specialization** instead of SFINAE complexity
- **CRTP pattern** for type safety with runtime flexibility
- **Thread-safe singleton registry** for concurrent access
- **Multi-step validation**: parse → deserialize → validate → set
- **Modern C++17** features throughout

## Requirements

- C++17 compiler (g++, clang++)
- No external dependencies
- CMake 3.17+ (optional)