#include <algorithm>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <format>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

class BigInt;

[[nodiscard]] BigInt operator+(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator-(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator*(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator/(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator%(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator<<(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator>>(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator&(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator^(const BigInt& lhs, const BigInt& rhs);
[[nodiscard]] BigInt operator|(const BigInt& lhs, const BigInt& rhs);

[[nodiscard]] std::strong_ordering operator<=>(const BigInt& lhs, const BigInt& rhs) noexcept;
[[nodiscard]] bool operator==(const BigInt& lhs, const BigInt& rhs) noexcept;

std::ostream& operator<<(std::ostream& os, const BigInt& value);

class BigInt final {
private:
    using Limb = std::uint32_t;
    using WLimb = std::uint64_t;
    using SignedLimb = std::int32_t;
    using WSignedLimb = std::int64_t;

    static constexpr inline int limb_bits = std::numeric_limits<Limb>::digits;
    static constexpr inline WLimb limb_base = static_cast<WLimb>(1) << limb_bits;

    // these values represent the largest powers of the bases 2 to 36 that are less than BigInt's base
    // note that power of 2 bases have zeros since this array is not used for them
    static constexpr inline Limb max_power_of_base[] = {
        0,          0,          0,          3486784401, 0,          1220703125, 2176782336,
        1977326743, 0,          3486784401, 1000000000, 2357947691, 429981696,  815730721,
        1475789056, 2562890625, 0,          410338673,  612220032,  893871739,  1280000000,
        1801088541, 2494357888, 3404825447, 191102976,  244140625,  308915776,  387420489,
        481890304,  594823321,  729000000,  887503681,  0,          1291467969, 1544804416,
        1838265625, 2176782336
    };

    // these values are the largest exponent that the bases 2 to 36 can be raised that result
    // in values less than BigInt's base (i.e. pow(15, max_digits_of_base[15]) = max_power_of_base[15])
    // the array also represents the most digits of a base from 2 to 36 that can fit in a BigInt limb
    static constexpr inline std::int8_t max_digits_of_base[] = {
        0, 0, 32, 20, 16, 13, 12, 11, 10, 10, 9, 9, 8, 8, 8, 8, 8, 7, 7,
        7, 7, 7,  7,  7,  6,  6,  6,  6,  6,  6, 6, 6, 6, 6, 6, 6, 6
    };

public:
    BigInt() noexcept = default;

    template<std::integral Integer>
    BigInt(Integer value) {
        if constexpr (std::is_signed_v<Integer>) {
            // multiplying by the sign should always get rid of any negatives
            // this handles the case of min signed integer values too because
            // casting them to the max unsigned integer and multiplying by
            // negative one should properly perform two's complement and prevent overflow
            sign = (value > 0) - (value < 0);
            parse_integer_magnitude(sign * static_cast<std::uintmax_t>(value));
        } else {
            sign = 1;
            parse_integer_magnitude(value);
        }
    }

    template<std::floating_point Float>
    explicit BigInt(Float value) {
        sign = std::signbit(value) ? -1 : 1;

        value = std::abs(std::trunc(value));

        switch (std::fpclassify(value)) {
        [[unlikely]] case FP_ZERO:
            sign = 0;
            return;
        [[unlikely]] case FP_INFINITE:
            [[fallthrough]];
        [[unlikely]] case FP_NAN:
            throw std::invalid_argument(std::format("invalid floating point input: {}", value));
        }

        int exponent;
        Float normalized_mantissa = std::frexp(value, &exponent);

        constexpr int mantissa_bits = std::numeric_limits<Float>::digits;

        if (exponent <= std::numeric_limits<std::uintmax_t>::digits) [[likely]] {
            parse_integer_magnitude(value);
        } else if constexpr (mantissa_bits <= std::numeric_limits<std::uintmax_t>::digits) {
            limbs.reserve((exponent + limb_bits - 1) / limb_bits);

            int remaining_exponent = exponent - mantissa_bits;
            int limbs_to_shift = remaining_exponent / limb_bits;
            int remaining_shift = remaining_exponent % limb_bits;

            limbs.resize(limbs_to_shift);

            std::uintmax_t scaled_mantissa = std::scalbn(normalized_mantissa, mantissa_bits);
            Limb carry = 0;
            while (scaled_mantissa != 0) {
                limbs.push_back(scaled_mantissa << remaining_shift | carry);
                carry = scaled_mantissa >> (limb_bits - remaining_shift);
                scaled_mantissa >>= limb_bits;
            }

            if (carry != 0) {
                limbs.push_back(carry);
            }
        } else {
            limbs.resize((exponent + limb_bits - 1) / limb_bits);

            int leading_bits = exponent % limb_bits;
            Float integer_part;
            normalized_mantissa = std::modf(std::scalbn(normalized_mantissa, (leading_bits == 0) ? limb_bits : leading_bits), &integer_part);

            for (std::size_t i = limbs.size(); i-- > 0;) {
                limbs[i] = integer_part;
                normalized_mantissa = std::modf(std::scalbn(normalized_mantissa, limb_bits), &integer_part);
            }
        }
    }

    explicit BigInt(std::string_view string, int base = 10);

    [[nodiscard]] BigInt operator+() const;
    [[nodiscard]] BigInt operator-() const;
    [[nodiscard]] BigInt operator~() const;

    BigInt& operator++();
    BigInt& operator--();

    [[nodiscard]] BigInt operator++(int);
    [[nodiscard]] BigInt operator--(int);

    BigInt& operator+=(const BigInt& other);
    BigInt& operator-=(const BigInt& other);
    BigInt& operator*=(const BigInt& other);
    BigInt& operator/=(const BigInt& other);
    BigInt& operator%=(const BigInt& other);

    BigInt& operator<<=(std::integral auto other) {
        if (is_zero()) [[unlikely]] {
            return *this;
        }

        if (other < 0) [[unlikely]] {
            return *this >>= -static_cast<std::uintmax_t>(other);
        }

        std::size_t shift = other;

        std::size_t limbs_to_shift = shift / limb_bits;
        std::size_t remaining_shift = shift % limb_bits;

        limbs.insert(limbs.begin(), limbs_to_shift, 0);

        if (remaining_shift != 0) {
            Limb carry = 0;
            for (std::size_t i = limbs_to_shift; i < limbs.size(); ++i) {
                Limb next_carry = limbs[i] >> (limb_bits - remaining_shift);
                limbs[i] = limbs[i] << remaining_shift | carry;
                carry = next_carry;
            }

            if (carry != 0) {
                limbs.push_back(carry);
            }
        }

        return *this;
    }

    BigInt& operator>>=(std::integral auto other) {
        if (is_zero()) [[unlikely]] {
            return *this;
        }

        if (other < 0) [[unlikely]] {
            return *this <<= -static_cast<std::uintmax_t>(other);
        }

        std::size_t shift = other;

        if (shift >= bit_length()) {
            return *this = BigInt();
        }

        std::size_t limbs_to_shift = shift / limb_bits;
        std::size_t remaining_shift = shift % limb_bits;

        std::shift_left(limbs.begin(), limbs.end(), limbs_to_shift);
        limbs.resize(limbs.size() - limbs_to_shift);

        if (remaining_shift != 0) {
            Limb carry = 0;
            std::size_t i = limbs.size();
            while (i-- > 0) {
                Limb next_carry = limbs[i] << (limb_bits - remaining_shift);
                limbs[i] = limbs[i] >> remaining_shift | carry;
                carry = next_carry;
            }

            if (limbs.back() == 0) {
                limbs.pop_back();
            }
        }

        return *this;
    }

    BigInt& operator&=(const BigInt& other);
    BigInt& operator^=(const BigInt& other);
    BigInt& operator|=(const BigInt& other);

    [[nodiscard]] std::size_t bit_length() const noexcept;

    [[nodiscard]] bool is_negative() const noexcept;
    [[nodiscard]] bool is_zero() const noexcept;
    [[nodiscard]] bool is_positive() const noexcept;

    [[nodiscard]] bool is_even() const noexcept;
    [[nodiscard]] bool is_odd() const noexcept;

    [[nodiscard]] explicit operator bool() const noexcept;

    template<std::integral Integer>
    [[nodiscard]] explicit operator Integer() const noexcept {
        Integer magnitude = 0;
        std::memcpy(&magnitude, limbs.data(), std::min(sizeof(Integer), sizeof(Limb) * limbs.size()));
        return sign * magnitude;
    }

    template<std::floating_point Float>
    [[nodiscard]] explicit operator Float() const noexcept {
        Float magnitude = 0;
        for (std::size_t i = limbs.size(); i-- > 0;) {
            magnitude = std::ldexp(magnitude, limb_bits) + limbs[i];
        }

        return sign * magnitude;
    }

    [[nodiscard]] std::string to_string(int base = 10) const;

    [[nodiscard]] static BigInt divide(const BigInt& a, const BigInt& b, BigInt* remainder);

    friend std::strong_ordering operator<=>(const BigInt& lhs, const BigInt& rhs) noexcept;

private:
    std::vector<Limb> limbs;
    int sign = 0;

    [[nodiscard]] static int compare_magnitude(const BigInt& a, const BigInt& b) noexcept;

    void parse_integer_magnitude(std::uintmax_t magnitude);
    [[nodiscard]] bool parse_power_of_2_base_string(std::string_view string, unsigned base);
    [[nodiscard]] bool parse_non_power_of_2_base_string(std::string_view string, unsigned base);

    void destructive_add(const BigInt& other);
    void destructive_subtract(const BigInt& other);
    void destructive_multiply(Limb small_int);

    void increment_magnitude();
    void decrement_magnitude();

    [[nodiscard]] std::size_t size_in_base(unsigned base) const noexcept;

    [[nodiscard]] std::string to_power_of_2_base_string(unsigned base) const;
    [[nodiscard]] std::string to_non_power_of_2_base_string(unsigned base) const;

    void strip_leading_zeros() noexcept;
};

[[nodiscard]] BigInt operator<<(const BigInt& lhs, std::integral auto rhs) {
    BigInt tmp = lhs;
    return tmp <<= rhs;
}

[[nodiscard]] BigInt operator>>(const BigInt& lhs, std::integral auto rhs) {
    BigInt tmp = lhs;
    return tmp >>= rhs;
}