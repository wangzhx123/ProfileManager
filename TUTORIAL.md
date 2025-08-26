# ProfileManager - Tutorial

A clean, modern C++17 framework for declarative configuration management with automatic registration, validation, and runtime configuration changes.

## Why ProfileManager?

**The Problem**: Traditional configuration systems require manual setup, lack type safety, have no validation, and are difficult to extend.

**The Solution**: ProfileManager provides:
- **Zero manual registration** - Just declare profiles and they're automatically available
- **Type safety** - Built-in support for primitives, custom validation via lambdas
- **Runtime naming** - Multiple instances of the same class with different configuration namespaces
- **Template specialization** - Clean extensibility for custom types
- **Thread safety** - Concurrent access protection built-in

## Why You Need the ProfileConfigured Base Template

The `ProfileConfigured<DerivedService>` base class provides:

1. **CRTP Type Safety** - Compile-time type resolution while allowing runtime naming
2. **Multiple Instances** - Same class type, different configuration namespaces
3. **Automatic Registration** - Member field initialization triggers profile registration
4. **Template Parameter Resolution** - Helps resolve `GetName()` at compile time
5. **AutoRegisterField** - The magic that makes `REGISTER_PROFILE` work

## Quick Start

### 1. Basic Service Setup

```cpp
#include "src/profile_manager.h"
using namespace holyhigh;

class MyService : public ProfileConfigured<MyService> {
public:
    MyService(const std::string& name) : name_(name) {}
    std::string GetName() const { return name_; }  // Required for CRTP
    
private:
    std::string name_;
    
    // Basic profiles - no validation
    REGISTER_PROFILE(bool, enabled, false);
    REGISTER_PROFILE(int, port, 8080);
    REGISTER_PROFILE(std::string, host, std::string("localhost"));
    
    // With validation lambda
    REGISTER_PROFILE(int, workers, 4, [this](int& val) -> bool {
        return val >= 1 && val <= 16;  // Must return bool
    });
};
```

### 2. Using Your Service

```cpp
int main() {
    // Create multiple instances
    MyService web("web_server");
    MyService api("api_server");
    
    // Access profiles via ProfileManager
    GetProfileManager().SetProfile("web_server.port", "3000");
    GetProfileManager().SetProfile("api_server.port", "4000");
    
    // Validation happens automatically
    bool ok = GetProfileManager().SetProfile("web_server.workers", "20");  // false - validation fails
    
    // Direct access to values
    std::cout << "Web port: " << web.port.get() << std::endl;  // 3000
    std::cout << "API port: " << api.port.get() << std::endl;  // 4000
    
    return 0;
}
```

### 3. Custom Types with Template Specialization

```cpp
// Define your custom type
struct DatabaseConfig {
    std::string host = "localhost";
    int port = 5432;
    
    std::string serialize() const {
        return host + ":" + std::to_string(port);
    }
};

// Specialize the deserializer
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

// Use in your service
class DatabaseService : public ProfileConfigured<DatabaseService> {
public:
    DatabaseService(const std::string& name) : name_(name) {}
    std::string GetName() const { return name_; }
    
private:
    std::string name_;
    
    REGISTER_PROFILE(DatabaseConfig, db_config, DatabaseConfig{}, [this](DatabaseConfig& cfg) -> bool {
        return cfg.port > 0 && cfg.port < 65536;  // Port validation
    });
};
```

## Key Concepts

### REGISTER_PROFILE Syntax

```cpp
// Simple registration (no validation)
REGISTER_PROFILE(type, name, default_value);

// With validation lambda
REGISTER_PROFILE(type, name, default_value, [this](type& val) -> bool {
    // Validation logic
    return val_is_valid;
});
```

### Profile Naming

Profiles are automatically named as `{service_name}.{field_name}`:

```cpp
MyService web("web_server");
// Creates profiles: web_server.enabled, web_server.port, etc.

MyService api("api_server");  
// Creates profiles: api_server.enabled, api_server.port, etc.
```

### Validation Process

1. **Parse** - Convert string to target type
2. **Deserialize** - Handle custom type conversion (template specialization)
3. **Validate** - Run lambda validation if provided
4. **Set** - Update the value if all steps pass

Any step fails → profile update rejected.

### Thread Safety

All operations are thread-safe:
- Profile registration (during construction)
- Setting/getting profile values
- Listing all profiles

## Advanced Usage

### Admin Interface

```cpp
struct Command {
    std::string action;    // "set_profile", "get_profile", "list_profiles"
    std::string name;      // Profile name
    std::string value;     // New value (for set)
};

std::string process_admin_command(const Command& cmd) {
    if (cmd.action == "set_profile") {
        return GetProfileManager().SetProfile(cmd.name, cmd.value) ? "success" : "failed";
    } else if (cmd.action == "get_profile") {
        std::string value = GetProfileManager().GetProfile(cmd.name);
        return value.empty() ? "failed" : value;
    } else if (cmd.action == "list_profiles") {
        auto profiles = GetProfileManager().ListProfiles();
        // Process list...
        return "success";
    }
    return "unknown_command";
}
```

### Error Handling in Validation

```cpp
REGISTER_PROFILE(int, retry_count, 3, [this](int& val) -> bool {
    if (val < 0) {
        std::cout << "Error: retry_count cannot be negative\n";
        return false;
    }
    if (val > 100) {
        std::cout << "Warning: high retry count: " << val << "\n";
        // Still allow it
        return true;
    }
    return true;
});
```

### Complex Custom Types

```cpp
struct ServerList {
    std::vector<std::string> servers;
    
    std::string serialize() const {
        std::string result;
        for (size_t i = 0; i < servers.size(); ++i) {
            if (i > 0) result += ",";
            result += servers[i];
        }
        return result;
    }
};

template<>
struct holyhigh::deserialize_profile<ServerList> {
    static std::string serialize(const ServerList& list) {
        return list.serialize();
    }
    
    static bool deserialize(const std::string& str, ServerList& list) {
        list.servers.clear();
        size_t start = 0;
        size_t end = str.find(',');
        
        while (end != std::string::npos) {
            list.servers.push_back(str.substr(start, end - start));
            start = end + 1;
            end = str.find(',', start);
        }
        list.servers.push_back(str.substr(start));
        return true;
    }
};
```

## Best Practices

### 1. Service Design
- Always inherit from `ProfileConfigured<YourClass>`
- Implement `GetName()` to return a unique service identifier
- Use meaningful, hierarchical service names

### 2. Profile Naming
- Use snake_case for profile field names
- Choose descriptive names that indicate purpose
- Group related settings logically

### 3. Validation
- Keep validation logic simple and fast
- Provide clear error messages
- Return `true` for valid values, `false` to reject
- Use warnings for concerning but acceptable values

### 4. Custom Types
- Implement template specialization for complex types
- Make serialization format human-readable
- Handle parsing errors gracefully in `deserialize()`
- Consider forward/backward compatibility

### 5. Thread Safety
- ProfileManager handles thread safety internally
- Your validation lambdas should be thread-safe
- Avoid complex operations in validation callbacks

## Building

```bash
# Direct compilation
g++ -std=c++17 -I./src -o demo examples/demo.cpp && ./demo

# Or use CMake
cmake -B build -S .
cmake --build build
./build/demo
```

## Complete Example

See `examples/demo.cpp` and `tests/test_profile_manager.cpp` for comprehensive examples showing:
- Multiple service instances
- Custom type specializations
- Validation callbacks
- Admin command processing
- Thread safety testing

## Summary

ProfileManager provides a clean, modern approach to configuration management:

1. **Inherit** from `ProfileConfigured<YourClass>`
2. **Implement** `GetName()` method
3. **Declare** profiles with `REGISTER_PROFILE`
4. **Specialize** `deserialize_profile<T>` for custom types
5. **Access** via `GetProfileManager()` interface

The framework handles all the complexity while providing type safety, validation, and extensibility through clean C++17 template techniques.