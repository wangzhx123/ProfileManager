#pragma once

#include <string>
#include <unordered_map>
#include <functional>
#include <memory>
#include <vector>
#include <mutex>
#include <iostream>
#include <type_traits>

/**
 * ProfileManager - Clean Modern Framework
 * 
 * Features:
 * ✅ CRTP-based design for multiple instances per service type
 * ✅ Runtime service naming via GetName() method
 * ✅ REGISTER_PROFILE(type, name, default, [validator])
 * ✅ Lambda validation callbacks (return true/false for validation)
 * ✅ Multi-step validation: parse -> deserialize -> validate -> set
 * ✅ Zero manual registration calls 
 * ✅ Automatic registration via member initialization
 * ✅ Custom types with template specialization
 * ✅ Thread-safe operations
 * ✅ Robust error handling at each step
 * 
 * Usage:
 * 
 * class MyService : public ProfileConfigured<MyService> {
 * public:
 *     MyService(const std::string& name) : name_(name) {}
 *     std::string GetName() const { return name_; }
 * 
 * private:
 *     std::string name_;
 *     REGISTER_PROFILE(int, counter, 0, [this](int& val) -> bool { 
 *         return val >= 0 && val <= 100;
 *     });
 *     REGISTER_PROFILE(bool, enabled, false);
 * };
 */

namespace holyhigh {

struct Command {
    std::string action;
    std::string name;
    std::string value;
    
    friend std::ostream& operator<<(std::ostream& os, const Command& cmd) {
        return os << "Command{action=" << cmd.action 
                  << ", name=" << cmd.name 
                  << ", value=" << cmd.value << "}";
    }
};

/**
 * 🎯 CLEAN TEMPLATE SPECIALIZATION APPROACH
 * 
 * Custom types can specialize deserialize_profile<T> if they need special handling.
 * Otherwise, the default implementation handles primitives and types with serialize() methods.
 */

// Primary template - handles all basic types and provides default behavior
template<typename T>
struct deserialize_profile {
    static std::string serialize(const T& value) {
        if constexpr (std::is_same_v<T, bool>) {
            return value ? "true" : "false";
        } else if constexpr (std::is_same_v<T, std::string>) {
            return value;
        } else if constexpr (std::is_arithmetic_v<T>) {
            return std::to_string(value);
        } else {
            // Try to call serialize() method if available, otherwise return "{}"
            return try_serialize(value);
        }
    }
    
    static bool deserialize(const std::string& str, T& value) {
        try {
            if constexpr (std::is_same_v<T, bool>) {
                if (str == "true" || str == "1") { value = true; return true; }
                if (str == "false" || str == "0") { value = false; return true; }
                return false;
            } else if constexpr (std::is_same_v<T, std::string>) {
                value = str;
                return true;
            } else if constexpr (std::is_same_v<T, int>) {
                value = std::stoi(str);
                return true;
            } else if constexpr (std::is_same_v<T, long>) {
                value = std::stol(str);
                return true;
            } else if constexpr (std::is_same_v<T, double>) {
                value = std::stod(str);
                return true;
            } else if constexpr (std::is_same_v<T, float>) {
                value = std::stof(str);
                return true;
            } else {
                // Default behavior for custom types: try default construction from "{}"
                if (str == "{}") {
                    value = T{};
                    return true;
                }
                return false;
            }
        } catch (const std::exception&) {
            return false;
        }
    }

private:
    // Helper to try calling serialize() method
    template<typename U>
    static auto try_serialize(const U& value) -> decltype(value.serialize()) {
        return value.serialize();
    }
    
    template<typename U>
    static std::string try_serialize(...) {
        return "{}";
    }
};

/**
 * Enhanced type accessor with multi-step validation using template specialization
 */
template<typename T>
struct ValidatingTypeAccessor {
    static std::string get_value(T* ptr) {
        return deserialize_profile<T>::serialize(*ptr);
    }
    
    // Multi-step validation: parse -> deserialize -> validate -> set
    template<typename ValidatorFunc>
    static bool set_value_with_validation(T* ptr, const std::string& str, ValidatorFunc validator) {
        // Step 1: Try to parse and deserialize using template specialization
        T temp_value;
        if (!deserialize_profile<T>::deserialize(str, temp_value)) {
            return false; // Parse/deserialize failed
        }
        
        // Step 2: Run validation check
        if (!validator(temp_value)) {
            return false; // Validation failed
        }
        
        // Step 3: All checks passed, set the value
        *ptr = temp_value;
        return true;
    }
    
    static bool set_value(T* ptr, const std::string& str) {
        // No validation version - just parse and set using template specialization
        return deserialize_profile<T>::deserialize(str, *ptr);
    }
};

/**
 * Profile data structure
 */
struct ProfileData {
    std::string service_name;
    std::string field_name;
    std::string full_path;
    
    std::function<std::string()> getter;
    std::function<bool(const std::string&)> setter;
};

/**
 * Global registry
 */
class ProfileRegistry {
public:
    static ProfileRegistry& instance() {
        static ProfileRegistry registry;
        return registry;
    }
    
    void register_profile(const ProfileData& data) {
        std::lock_guard<std::mutex> lock(mutex_);
        profiles_[data.full_path] = data;
    }
    
    bool set_profile(const std::string& full_path, const std::string& value) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = profiles_.find(full_path);
        if (it == profiles_.end()) {
            return false;
        }
        
        return it->second.setter(value);
    }
    
    std::string get_profile(const std::string& full_path) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = profiles_.find(full_path);
        if (it == profiles_.end()) {
            return "";
        }
        return it->second.getter();
    }
    
    std::vector<std::string> list_all() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::string> result;
        for (const auto& pair : profiles_) {
            result.push_back(pair.first);
        }
        return result;
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, ProfileData> profiles_;
};

/**
 * 🎯 CRTP Base Class for Profile-Configured Services
 * 
 * Why you need this base template:
 * 1. CRTP provides compile-time type safety while allowing runtime naming
 * 2. Enables multiple instances of the same class type with different names  
 * 3. Automatic profile registration during member initialization
 * 4. Template parameter helps resolve the correct GetName() at compile time
 * 5. Provides the AutoRegisterField template that handles the registration magic
 */
template<typename DerivedService>
class ProfileConfigured {
public:
    ProfileConfigured() = default;

protected:
    template<typename T>
    class AutoRegisterField {
    public:
        AutoRegisterField(T default_value, 
                         DerivedService* service,
                         const std::string& field_name,
                         std::function<bool(T&)> validator = {})
            : value_(default_value) {
            
            // Get service name at runtime via GetName()
            std::string service_name = service->GetName();
            std::string full_path = service_name + "." + field_name;
            
            ProfileData data;
            data.service_name = service_name;
            data.field_name = field_name;
            data.full_path = full_path;
            
            data.getter = [this]() -> std::string {
                return ValidatingTypeAccessor<T>::get_value(&value_);
            };
            
            // Setter with validation if provided
            if (validator) {
                data.setter = [this, validator](const std::string& str) -> bool {
                    return ValidatingTypeAccessor<T>::set_value_with_validation(&value_, str, validator);
                };
            } else {
                data.setter = [this](const std::string& str) -> bool {
                    return ValidatingTypeAccessor<T>::set_value(&value_, str);
                };
            }
            
            ProfileRegistry::instance().register_profile(data);
        }
        
        // Implicit conversion to T
        operator T&() { return value_; }
        operator const T&() const { return value_; }
        
        // Assignment operators
        AutoRegisterField& operator=(const T& other) {
            value_ = other;
            return *this;
        }
        
        // Access operators
        T& operator*() { return value_; }
        const T& operator*() const { return value_; }
        T* operator->() { return &value_; }
        const T* operator->() const { return &value_; }
        
        // Get raw value
        T& get() { return value_; }
        const T& get() const { return value_; }
        
    private:
        T value_;
    };
};

/**
 * 🎯 CLEAN PROFILE REGISTRATION MACROS
 */

// 3-parameter version (no validation)
#define REGISTER_PROFILE_3(type, name, default_val) \
    AutoRegisterField<type> name{default_val, this, #name};

// 4-parameter version (with validation)
#define REGISTER_PROFILE_4(type, name, default_val, validator) \
    AutoRegisterField<type> name{default_val, this, #name, validator};

// Macro dispatcher
#define GET_PROFILE_MACRO(_1,_2,_3,_4,NAME,...) NAME
#define REGISTER_PROFILE(...) GET_PROFILE_MACRO(__VA_ARGS__, REGISTER_PROFILE_4, REGISTER_PROFILE_3)(__VA_ARGS__)

/**
 * ProfileManager interface
 */
class ProfileManager {
public:
    static bool SetProfile(const std::string& full_path, const std::string& value) {
        return ProfileRegistry::instance().set_profile(full_path, value);
    }
    
    static std::string GetProfile(const std::string& full_path) {
        return ProfileRegistry::instance().get_profile(full_path);
    }
    
    static std::vector<std::string> ListProfiles() {
        return ProfileRegistry::instance().list_all();
    }
};

// Global accessor
inline ProfileManager& GetProfileManager() {
    static ProfileManager instance;
    return instance;
}

} // namespace holyhigh

/**
 * 🎯 EXAMPLE TEMPLATE SPECIALIZATIONS FOR CUSTOM TYPES
 * 
 * Custom types can specialize deserialize_profile<T> for custom serialization/deserialization.
 * This is much cleaner than SFINAE or member method detection.
 */

// Example specialization for a hypothetical Point type
/*
struct Point { int x, y; };

template<>
struct holyhigh::deserialize_profile<Point> {
    static std::string serialize(const Point& p) {
        return "(" + std::to_string(p.x) + "," + std::to_string(p.y) + ")";
    }
    
    static bool deserialize(const std::string& str, Point& p) {
        if (str.find('(') != std::string::npos && str.find(')') != std::string::npos) {
            size_t start = str.find('(');
            size_t comma = str.find(',');
            size_t end = str.find(')');
            if (start != std::string::npos && comma != std::string::npos && end != std::string::npos) {
                try {
                    p.x = std::stoi(str.substr(start + 1, comma - start - 1));
                    p.y = std::stoi(str.substr(comma + 1, end - comma - 1));
                    return true;
                } catch (...) {}
            }
        }
        return false;
    }
};
*/

/**
 * 🎯 CLEAN USAGE EXAMPLE:
 * 
 * class MyService : public holyhigh::ProfileConfigured<MyService> {
 * public:
 *     MyService(const std::string& name) : name_(name) {}
 *     std::string GetName() const { return name_; }
 * 
 * private:
 *     std::string name_;
 *     
 *     // Simple registration without validation
 *     REGISTER_PROFILE(bool, enabled, false);
 *     
 *     // With validation lambda
 *     REGISTER_PROFILE(int, counter, 0, [this](int& val) -> bool { 
 *         return val >= 0 && val <= 100;
 *     });
 *     
 *     REGISTER_PROFILE(std::string, server_url, std::string("localhost"), [this](std::string& val) -> bool {
 *         return !val.empty() && val.find("://") != std::string::npos;
 *     });
 * };
 * 
 * // Usage:
 * MyService service1("web_server_1");
 * MyService service2("web_server_2");
 * 
 * GetProfileManager().SetProfile("web_server_1.counter", "50");  // OK
 * GetProfileManager().SetProfile("web_server_1.counter", "150"); // Validation fails
 */