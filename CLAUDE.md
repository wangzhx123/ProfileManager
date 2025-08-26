# ProfileManager - Clean Modern Framework

## Project Overview

A clean, modern C++17 framework for declarative configuration management using CRTP (Curiously Recurring Template Pattern) and template specialization.

## Architecture

### Core Components

1. **ProfileConfigured<T>** - CRTP base class providing automatic profile registration
2. **deserialize_profile<T>** - Template specialization point for custom types  
3. **REGISTER_PROFILE** - Clean macro for declarative profile registration
4. **ProfileManager** - Thread-safe singleton for profile operations

### Key Design Principles

- **No legacy burden** - Clean, modern C++17 implementation
- **Template specialization** instead of SFINAE complexity
- **CRTP pattern** for type safety with runtime flexibility
- **Zero manual registration** - Automatic via member initialization
- **Thread-safe by design** - Concurrent access protection

## File Structure

```
ProfileManager/
├── src/
│   └── profile_manager.h     # Complete framework implementation
├── examples/
│   └── demo.cpp              # Usage examples
├── tests/
│   └── test_profile_manager.cpp  # Comprehensive test suite
├── build_and_run.sh          # Build automation script
├── CMakeLists.txt            # Build configuration
├── README.md                 # Quick start guide
└── TUTORIAL.md               # Complete documentation
```

## Usage Pattern

```cpp
class MyService : public ProfileConfigured<MyService> {
public:
    MyService(const std::string& name) : name_(name) {}
    std::string GetName() const { return name_; }

private:
    std::string name_;
    
    REGISTER_PROFILE(bool, enabled, false);
    REGISTER_PROFILE(int, port, 8080, [this](int& val) -> bool {
        return val > 0 && val < 65536;
    });
};
```

## Build Commands

```bash
# Complete build and test
./build_and_run.sh

# Individual components
./build_and_run.sh demo     # Demo only
./build_and_run.sh test     # Tests only
./build_and_run.sh clean    # Clean artifacts

# Manual build
g++ -std=c++17 -I./src -o demo examples/demo.cpp && ./demo
```

## Development Standards

### Code Quality
- C++17 standard library only
- No external dependencies
- Header-only implementation for simplicity
- Comprehensive test coverage

### Performance
- Template specialization for compile-time dispatch
- Direct field access (no runtime overhead)
- Thread-safe singleton registry
- Minimal memory allocation

### Documentation
- Complete tutorial with examples
- Inline code documentation
- Best practices guidance
- Architecture explanation

## Testing

Comprehensive test suite covering:
- Basic registration and type operations
- Validation callbacks and error handling
- Thread safety (500/500 concurrent operations)
- Admin interface functionality
- Multiple service instances
- Custom type specializations

All tests must pass before any changes are committed.