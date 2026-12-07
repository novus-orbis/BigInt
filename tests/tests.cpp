// Some AI generated tests for the BigInt class

#include <bigint.hpp>

#include <cmath>
#include <cstddef>
#include <iterator>
#include <limits>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

void expect(bool condition, std::string_view message) {
    if (!condition) {
        throw std::runtime_error(std::string(message));
    }
}

void expect_string(const BigInt& value, std::string_view expected) {
    expect(value.to_string() == expected,
           "expected " + std::string(expected) + ", got " + value.to_string());
}

template<typename Exception, typename Function>
void expect_throws(Function&& function) {
    try {
        std::forward<Function>(function)();
    } catch (const Exception&) {
        return;
    }

    throw std::runtime_error("expected exception was not thrown");
}

void test_construction_and_parsing() {
    expect_string(BigInt(), "0");
    expect_string(BigInt(0), "0");
    expect_string(BigInt(-12345), "-12345");
    expect_string(BigInt(12345U), "12345");
    expect_string(BigInt(12.9), "12");
    expect_string(BigInt(-12.9), "-12");

    expect_string(BigInt("  +123456789012345678901234567890  "), "123456789012345678901234567890");
    expect_string(BigInt("-00042"), "-42");
    expect_string(BigInt("0", 0), "0");
    expect_string(BigInt("0xff", 0), "255");
    expect_string(BigInt("0b101101", 0), "45");
    expect_string(BigInt("077", 0), "63");
    expect_string(BigInt("ff", 16), "255");
    expect_string(BigInt("Z", 36), "35");

    expect_throws<std::invalid_argument>([] { BigInt(""); });
    expect_throws<std::invalid_argument>([] { BigInt("12x"); });
    expect_throws<std::invalid_argument>([] { BigInt("2", 2); });
    expect_throws<std::invalid_argument>([] { BigInt("10", 1); });
    expect_throws<std::invalid_argument>([] { BigInt("10", 37); });
    expect_throws<std::invalid_argument>([] { BigInt(std::numeric_limits<double>::infinity()); });
    expect_throws<std::invalid_argument>([] { BigInt(std::numeric_limits<double>::quiet_NaN()); });
}

void test_formatting_and_conversion() {
    const BigInt value(255);
    expect(value.to_string(2) == "11111111", "binary formatting");
    expect(value.to_string(8) == "377", "octal formatting");
    expect(value.to_string(10) == "255", "decimal formatting");
    expect(value.to_string(16) == "ff", "hexadecimal formatting");
    expect(value.to_string(36) == "73", "base-36 formatting");
    expect(BigInt("-12345678901234567890").to_string() == "-12345678901234567890",
           "large negative decimal formatting");

    expect(BigInt("11111111", 2) == value, "binary parsing round-trip");
    expect(BigInt("377", 8) == value, "octal parsing round-trip");
    expect(BigInt("ff", 16) == value, "hexadecimal parsing round-trip");

    expect(static_cast<int>(BigInt("-123")) == -123, "integer conversion");
    expect(static_cast<double>(BigInt("-125")) == -125.0, "floating-point conversion");
    expect(static_cast<bool>(BigInt(1)), "nonzero value converts to true");
    expect(!static_cast<bool>(BigInt(0)), "zero converts to false");

    std::ostringstream stream;
    stream << BigInt("12345678901234567890");
    expect(stream.str() == "12345678901234567890", "stream output");
    expect_throws<std::invalid_argument>([&] { (void)value.to_string(1); });
}

void test_arithmetic() {
    const BigInt large("12345678901234567890");
    expect_string(large + BigInt("9876543210"), "12345678911111111100");
    expect_string(large - BigInt("12345678901234567891"), "-1");
    expect_string(BigInt("123456789") * BigInt("987654321"), "121932631112635269");

    expect_string(BigInt("100000000000000000000") / BigInt(3), "33333333333333333333");
    expect_string(BigInt("100000000000000000000") % BigInt(3), "1");
    expect_string(BigInt(-17) / BigInt(5), "-3");
    expect_string(BigInt(-17) % BigInt(5), "-2");
    expect_string(BigInt(17) / BigInt(-5), "-3");
    expect_string(BigInt(17) % BigInt(-5), "2");
    expect_string(BigInt(7) / BigInt(10), "0");
    expect_string(BigInt(7) % BigInt(10), "7");

    BigInt assigned(12);
    assigned += BigInt(8);
    expect_string(assigned, "20");
    assigned -= BigInt(30);
    expect_string(assigned, "-10");
    assigned *= BigInt(-3);
    expect_string(assigned, "30");
    assigned /= BigInt(4);
    expect_string(assigned, "7");
    assigned %= BigInt(4);
    expect_string(assigned, "3");

    expect_throws<std::invalid_argument>([] { (void)(BigInt(1) / BigInt(0)); });
    expect_throws<std::invalid_argument>([] { (void)(BigInt(1) % BigInt(0)); });
}

void test_unary_and_increment_operators() {
    expect_string(+BigInt(-9), "-9");
    expect_string(-BigInt(-9), "9");
    expect_string(~BigInt(5), "-6");

    BigInt value(-1);
    expect_string(++value, "0");
    expect_string(++value, "1");
    expect_string(--value, "0");
    expect_string(--value, "-1");

    BigInt post(4);
    expect_string(post++, "4");
    expect_string(post, "5");
    expect_string(post--, "5");
    expect_string(post, "4");
}

void test_comparisons_and_properties() {
    expect(BigInt(10) > BigInt(2), "positive magnitude ordering");
    expect(BigInt(-10) < BigInt(-2), "negative magnitude ordering");
    expect(BigInt(-1) < BigInt(0), "negative is less than zero");
    expect(BigInt(0) == BigInt("000"), "zero representations compare equal");
    expect(BigInt("12345678901234567890") > BigInt("12345678901234567889"),
           "large value ordering");

    expect(BigInt(0).bit_length() == 0, "zero bit length");
    expect(BigInt(1).bit_length() == 1, "one bit length");
    expect(BigInt(8).bit_length() == 4, "power-of-two bit length");
    expect(BigInt(-8).bit_length() == 4, "negative bit length uses magnitude");
    expect(BigInt(-3).is_negative(), "negative property");
    expect(BigInt(0).is_zero(), "zero property");
    expect(BigInt(3).is_positive(), "positive property");
    expect(BigInt(0).is_even(), "zero is even");
    expect(BigInt(-4).is_even(), "negative even property");
    expect(BigInt(7).is_odd(), "odd property");
}

void test_shifts_and_bitwise_operators() {
    expect_string(BigInt(1) << 40, "1099511627776");
    expect_string(BigInt("1099511627776") >> 40, "1");
    expect_string(BigInt(40) << -2, "10");
    expect_string(BigInt(40) >> -2, "160");
    expect_string(BigInt(3) >> 10, "0");

    expect_string(BigInt(12) & BigInt(10), "8");
    expect_string(BigInt(12) | BigInt(10), "14");
    expect_string(BigInt(12) ^ BigInt(10), "6");
    expect_string(BigInt(-5) & BigInt(3), "3");
    expect_string(BigInt(-5) | BigInt(3), "-5");
    expect_string(BigInt(-5) ^ BigInt(3), "-8");

    BigInt shifted(1);
    shifted <<= 32;
    expect_string(shifted, "4294967296");
    shifted >>= 31;
    expect_string(shifted, "2");
}

} // namespace

int main() {
    constexpr std::pair<std::string_view, void (*)()> tests[] = {
        {"construction and parsing", test_construction_and_parsing},
        {"formatting and conversion", test_formatting_and_conversion},
        {"arithmetic", test_arithmetic},
        {"unary and increment operators", test_unary_and_increment_operators},
        {"comparisons and properties", test_comparisons_and_properties},
        {"shifts and bitwise operators", test_shifts_and_bitwise_operators},
    };

    std::size_t failures = 0;
    for (const auto& [name, run] : tests) {
        try {
            run();
            std::cout << "[PASS] " << name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": " << error.what() << '\n';
        } catch (...) {
            ++failures;
            std::cerr << "[FAIL] " << name << ": unknown exception\n";
        }
    }

    std::cout << (std::size(tests) - failures) << '/' << std::size(tests) << " test groups passed\n";
    return failures == 0 ? 0 : 1;
}
