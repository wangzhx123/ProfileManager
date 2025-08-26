/**
 * ProfileManager Tests
 * 
 * Comprehensive test suite for the ultimate ProfileManager solution
 */

#include "../src/profile_manager.h"
#include <iostream>
#include <cassert>
#include <thread>
#include <vector>
#include <atomic>

using namespace holyhigh;

/**
 * Test custom type
 */
struct TestRange {
    int min = 0;
    int max = 100;
    
    // Keep the serialize method for display
    std::string serialize() const {
        return std::to_string(min) + "," + std::to_string(max);
    }
    
    bool operator==(const TestRange& other) const {
        return min == other.min && max == other.max;
    }
};

/**
 * 🎯 TEMPLATE SPECIALIZATION for TestRange
 * 
 * Clean template specialization approach - much better than member method detection!
 */
template<>
struct holyhigh::deserialize_profile<TestRange> {
    static std::string serialize(const TestRange& range) {
        return range.serialize();
    }
    
    static bool deserialize(const std::string& str, TestRange& range) {
        // Enhanced bracket syntax [min, max] parsing
        if (str.find('[') != std::string::npos && str.find(']') != std::string::npos) {
            size_t start = str.find('[');
            size_t comma = str.find(',');
            size_t end = str.find(']');
            if (start != std::string::npos && comma != std::string::npos && end != std::string::npos) {
                try {
                    // Parse with whitespace handling
                    std::string min_str = str.substr(start + 1, comma - start - 1);
                    std::string max_str = str.substr(comma + 1, end - comma - 1);
                    
                    // Remove whitespace
                    min_str.erase(0, min_str.find_first_not_of(" \t"));
                    min_str.erase(min_str.find_last_not_of(" \t") + 1);
                    max_str.erase(0, max_str.find_first_not_of(" \t"));
                    max_str.erase(max_str.find_last_not_of(" \t") + 1);
                    
                    range.min = std::stoi(min_str);
                    range.max = std::stoi(max_str);
                    return true;
                } catch (...) {
                    return false;
                }
            }
        }
        return false;
    }
};

/**
 * Test service with all supported types
 */
class TestService : public ProfileConfigured<TestService> {
public:
    TestService(const std::string& service_name = "test_service") : service_name_(service_name) {
        callback_count = 0;
    }
    
    std::string GetName() const { return service_name_; }
    
    // Test accessors
    bool get_enabled() const { return enabled.get(); }
    int get_counter() const { return counter.get(); }
    std::string get_message() const { return message.get(); }
    double get_ratio() const { return ratio.get(); }
    float get_factor() const { return factor.get(); }
    long get_timestamp() const { return timestamp.get(); }
    TestRange get_range() const { return range.get(); }
    
    int get_callback_count() const { return callback_count; }

private:
    std::string service_name_;
    std::atomic<int> callback_count{0};

    // Test all supported types with callbacks
    REGISTER_PROFILE(bool, enabled, false);
    
    REGISTER_PROFILE(int, counter, 0, [this](int& val) -> bool {
        callback_count++;
        return true;
    });
    
    REGISTER_PROFILE(std::string, message, std::string("hello"));
    
    REGISTER_PROFILE(double, ratio, 1.5, [this](double& val) -> bool {
        callback_count++;
        return true;
    });
    
    REGISTER_PROFILE(float, factor, 2.0f);
    
    REGISTER_PROFILE(long, timestamp, 123456789L);
    
    REGISTER_PROFILE(TestRange, range, TestRange{}, [this](TestRange& val) -> bool {
        callback_count++;
        return true;
    });
};

/**
 * Test functions
 */
void test_basic_registration() {
    std::cout << "🧪 Testing basic registration...\n";
    
    TestService service;
    
    auto profiles = GetProfileManager().ListProfiles();
    assert(profiles.size() == 7); // All 7 fields should be registered
    
    // Check that all expected profiles exist
    std::vector<std::string> expected = {
        "test_service.enabled",
        "test_service.counter", 
        "test_service.message",
        "test_service.ratio",
        "test_service.factor",
        "test_service.timestamp",
        "test_service.range"
    };
    
    for (const auto& expected_profile : expected) {
        bool found = false;
        for (const auto& profile : profiles) {
            if (profile == expected_profile) {
                found = true;
                break;
            }
        }
        assert(found);
    }
    
    std::cout << "✅ Basic registration test passed\n";
}

void test_type_operations() {
    std::cout << "🧪 Testing type operations...\n";
    
    TestService service;
    
    // Test boolean
    assert(GetProfileManager().SetProfile("test_service.enabled", "true"));
    assert(service.get_enabled() == true);
    assert(GetProfileManager().GetProfile("test_service.enabled") == "true");
    
    // Test integer
    assert(GetProfileManager().SetProfile("test_service.counter", "42"));
    assert(service.get_counter() == 42);
    assert(GetProfileManager().GetProfile("test_service.counter") == "42");
    
    // Test string
    assert(GetProfileManager().SetProfile("test_service.message", "world"));
    assert(service.get_message() == "world");
    assert(GetProfileManager().GetProfile("test_service.message") == "world");
    
    // Test double
    assert(GetProfileManager().SetProfile("test_service.ratio", "3.14159"));
    assert(std::abs(service.get_ratio() - 3.14159) < 0.00001);
    
    // Test float
    assert(GetProfileManager().SetProfile("test_service.factor", "2.5"));
    assert(std::abs(service.get_factor() - 2.5f) < 0.0001f);
    
    // Test long
    assert(GetProfileManager().SetProfile("test_service.timestamp", "987654321"));
    assert(service.get_timestamp() == 987654321L);
    
    // Test custom type
    assert(GetProfileManager().SetProfile("test_service.range", "[10, 20]"));
    TestRange expected_range;
    expected_range.min = 10;
    expected_range.max = 20;
    assert(service.get_range() == expected_range);
    
    std::cout << "✅ Type operations test passed\n";
}

void test_callbacks() {
    std::cout << "🧪 Testing callbacks...\n";
    
    TestService service;
    
    int initial_count = service.get_callback_count();
    
    // Trigger callbacks
    GetProfileManager().SetProfile("test_service.counter", "100");
    GetProfileManager().SetProfile("test_service.ratio", "2.718");
    GetProfileManager().SetProfile("test_service.range", "[5, 15]");
    
    // Wait a bit for potential threading issues
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    assert(service.get_callback_count() == initial_count + 3);
    
    std::cout << "✅ Callbacks test passed\n";
}

void test_type_validation() {
    std::cout << "🧪 Testing type validation...\n";
    
    TestService service;
    
    // Test invalid values should fail
    assert(!GetProfileManager().SetProfile("test_service.counter", "not_a_number"));
    assert(!GetProfileManager().SetProfile("test_service.enabled", "maybe"));
    assert(!GetProfileManager().SetProfile("test_service.ratio", "invalid"));
    assert(!GetProfileManager().SetProfile("nonexistent.profile", "value"));
    
    // Values should remain unchanged
    assert(service.get_counter() == 0);
    assert(service.get_enabled() == false);
    assert(std::abs(service.get_ratio() - 1.5) < 0.0001);
    
    std::cout << "✅ Type validation test passed\n";
}

void test_thread_safety() {
    std::cout << "🧪 Testing thread safety...\n";
    
    TestService service;
    
    std::atomic<int> success_count{0};
    std::vector<std::thread> threads;
    
    // Launch multiple threads doing concurrent operations
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&, i]() {
            for (int j = 0; j < 50; ++j) {
                bool result1 = GetProfileManager().SetProfile("test_service.counter", std::to_string(i * 50 + j));
                bool result2 = GetProfileManager().SetProfile("test_service.enabled", (j % 2 == 0) ? "true" : "false");
                std::string value = GetProfileManager().GetProfile("test_service.counter");
                
                if (result1 && result2 && !value.empty()) {
                    success_count++;
                }
            }
        });
    }
    
    // Wait for all threads
    for (auto& t : threads) {
        t.join();
    }
    
    // Should have high success rate
    assert(success_count.load() > 400); // At least 80% success
    
    std::cout << "✅ Thread safety test passed (success rate: " << success_count.load() << "/500)\n";
}

void test_admin_interface() {
    std::cout << "🧪 Testing admin interface...\n";
    
    TestService service;
    
    // Test admin commands
    Command set_cmd = {"set_profile", "test_service.enabled", "true"};
    Command get_cmd = {"get_profile", "test_service.enabled", ""};
    Command invalid_cmd = {"invalid_action", "test", ""};
    
    // Simple admin processor
    auto process_command = [](const Command& cmd) -> std::string {
        if (cmd.action == "set_profile") {
            return GetProfileManager().SetProfile(cmd.name, cmd.value) ? "success" : "failed";
        } else if (cmd.action == "get_profile") {
            std::string value = GetProfileManager().GetProfile(cmd.name);
            return value.empty() ? "failed" : value;
        }
        return "failed";
    };
    
    assert(process_command(set_cmd) == "success");
    assert(process_command(get_cmd) == "true");
    assert(process_command(invalid_cmd) == "failed");
    
    // Verify the change took effect
    assert(service.get_enabled() == true);
    
    std::cout << "✅ Admin interface test passed\n";
}

void test_multiple_services() {
    std::cout << "🧪 Testing multiple services...\n";
    
    class Service1 : public ProfileConfigured<Service1> {
    public:
        Service1(const std::string& name = "service1") : name_(name) {}
        std::string GetName() const { return name_; }
        int get_value() const { return value.get(); }
    private:
        std::string name_;
        REGISTER_PROFILE(int, value, 1);
    };
    
    class Service2 : public ProfileConfigured<Service2> {
    public:
        Service2(const std::string& name = "service2") : name_(name) {}
        std::string GetName() const { return name_; }
        int get_value() const { return value.get(); }
    private:
        std::string name_;
        REGISTER_PROFILE(int, value, 2);
    };
    
    Service1 s1;
    Service2 s2;
    
    // Set different values
    GetProfileManager().SetProfile("service1.value", "10");
    GetProfileManager().SetProfile("service2.value", "20");
    
    // Verify independence
    assert(s1.get_value() == 10);
    assert(s2.get_value() == 20);
    
    // Check profile count
    auto profiles = GetProfileManager().ListProfiles();
    bool found_s1 = false, found_s2 = false;
    for (const auto& profile : profiles) {
        if (profile == "service1.value") found_s1 = true;
        if (profile == "service2.value") found_s2 = true;
    }
    assert(found_s1 && found_s2);
    
    std::cout << "✅ Multiple services test passed\n";
}

/**
 * Main test runner
 */
int main() {
    std::cout << "=== 🧪 ProfileManager Test Suite ===\n\n";
    
    try {
        test_basic_registration();
        test_type_operations();
        test_callbacks();
        test_type_validation();
        test_thread_safety();
        test_admin_interface();
        test_multiple_services();
        
        std::cout << "\n🎉 === ALL TESTS PASSED! ===\n";
        std::cout << "✅ Basic registration works\n";
        std::cout << "✅ All type operations work\n"; 
        std::cout << "✅ Callbacks execute correctly\n";
        std::cout << "✅ Type validation prevents errors\n";
        std::cout << "✅ Thread safety is maintained\n";
        std::cout << "✅ Admin interface functions properly\n";
        std::cout << "✅ Multiple services work independently\n";
        std::cout << "\n🚀 ProfileManager is ready for production!\n";
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "❌ Test failed with unknown exception\n";
        return 1;
    }
}