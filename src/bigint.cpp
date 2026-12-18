#include <array>
#include <bit>
#include <cassert>
#include <format>
#include <stdexcept>
#include <utility>

#include "bigint.hpp"

static constexpr auto digit_value = [] {
    std::array<std::uint8_t, std::numeric_limits<char>::max() + 1> result;

    for (std::size_t i = 0; i < result.size(); ++i) {
        if (i >= '0' && i <= '9') {
            result[i] = i - '0';
        } else if (i >= 'A' && i <= 'Z') {
            result[i] = i - 'A' + 10;
        } else if (i >= 'a' && i <= 'z') {
            result[i] = i - 'a' + 10;
        } else {
            result[i] = 36;
        }
    }

    return result;
}();

static constexpr char digit_char[] = "0123456789abcdefghijklmnopqrstuvwxyz";

BigInt operator+(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp += rhs;
}

BigInt operator-(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp -= rhs;
}

BigInt operator*(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp *= rhs;
}

BigInt operator/(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp /= rhs;
}

BigInt operator%(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp %= rhs;
}

BigInt operator<<(const BigInt& lhs, const BigInt& rhs) {
    return lhs << static_cast<std::size_t>(rhs);
}

BigInt operator>>(const BigInt& lhs, const BigInt& rhs) {
    return lhs >> static_cast<std::size_t>(rhs);
}

BigInt operator&(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp &= rhs;
}

BigInt operator^(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp ^= rhs;
}

BigInt operator|(const BigInt& lhs, const BigInt& rhs) {
    BigInt tmp = lhs;
    return tmp |= rhs;
}

std::strong_ordering operator<=>(const BigInt& lhs, const BigInt& rhs) noexcept {
    if (&lhs == &rhs || (lhs.is_zero() && rhs.is_zero())) [[unlikely]] {
        return std::strong_ordering::equal;
    }

    if (lhs.sign != rhs.sign) {
        return lhs.sign <=> rhs.sign;
    }

    return BigInt::compare_magnitude(lhs, rhs) * lhs.sign <=> 0;
}

bool operator==(const BigInt& lhs, const BigInt& rhs) noexcept {
    return lhs <=> rhs == 0;
}

std::ostream& operator<<(std::ostream& os, const BigInt& value) {
    return os << value.to_string();
}

BigInt::BigInt(std::string_view string, int base) {
    if ((base < 2 || base > 36) && base != 0) [[unlikely]] {
        throw std::invalid_argument("base must be >= 2 and <= 36, or 0");
    }

    auto invalid_string = [string, base]() {
        return std::invalid_argument(std::format("invalid string for base {}: '{}'", base, string));
    };

    if (string.empty()) [[unlikely]] {
        throw invalid_string();
    }

    auto it = string.begin();
    auto end = string.end();

    auto is_space = [](char c) { return c == ' ' || c == '\t' || (c >= '\n' && c <= '\r'); };

    while (it != end && is_space(*it)) {
        ++it;
    }

    if (it == end) [[unlikely]] {
        throw invalid_string();
    }

    while (end != it && is_space(*(end - 1))) {
        --end;
    }

    sign = 1;
    switch (*it) {
    case '-':
        sign = -1;
        [[fallthrough]];
    case '+':
        if (++it == end) [[unlikely]] {
            throw invalid_string();
        }
    }

    if (base == 0) {
        base = 10;
        if (*it == '0') {
            base = 8;
            if (++it != end) {
                if (*it == 'X' || *it == 'x') {
                    base = 16;
                } else if (*it == 'B' || *it == 'b') {
                    base = 2;
                }

                if (base != 8 && ++it == end) [[unlikely]] {
                    throw invalid_string();
                }
            }
        }
    }

    while (it != end && *it == '0') {
        ++it;
    }

    if (it == end) [[unlikely]] {
        sign = 0;
        return;
    }

    bool success;
    if (std::has_single_bit<unsigned>(base)) {
        success = parse_power_of_2_base_string(std::string_view(it, end), base);
    } else {
        success = parse_non_power_of_2_base_string(std::string_view(it, end), base);
    }

    if (!success) [[unlikely]] {
        throw invalid_string();
    }
}

BigInt BigInt::operator+() const {
    return *this;
}

BigInt BigInt::operator-() const {
    BigInt tmp = *this;
    tmp.sign = -tmp.sign;
    return tmp;
}

BigInt BigInt::operator~() const {
    BigInt tmp = -*this;
    return --tmp;
}

BigInt& BigInt::operator++() {
    if (is_positive()) {
        increment_magnitude();
    } else if (is_negative()) {
        decrement_magnitude();
        if (limbs.empty()) {
            sign = 0;
        }
    } else {
        limbs.resize(1, 1);
        sign = 1;
    }

    return *this;
}

BigInt& BigInt::operator--() {
    if (is_positive()) {
        decrement_magnitude();
        if (limbs.empty()) {
            sign = 0;
        }
    } else if (is_negative()) {
        increment_magnitude();
    } else {
        limbs.resize(1, 1);
        sign = -1;
    }

    return *this;
}

BigInt& BigInt::operator+=(const BigInt& other) {
    if (other.is_zero()) [[unlikely]] {
        return *this;
    }

    if (is_zero()) [[unlikely]] {
        return *this = other;
    }

    if (sign == other.sign) {
        destructive_add(other);
    } else {
        destructive_subtract(other);
    }

    return *this;
}

BigInt BigInt::operator++(int) {
    BigInt previous = *this;
    ++*this;
    return previous;
}

BigInt BigInt::operator--(int) {
    BigInt previous = *this;
    --*this;
    return previous;
}

BigInt& BigInt::operator-=(const BigInt& other) {
    if (other.is_zero()) [[unlikely]] {
        return *this;
    }

    if (is_zero()) [[unlikely]] {
        *this = other;
        sign = -sign;
        return *this;
    }

    if (sign == other.sign) {
        destructive_subtract(other);
    } else {
        destructive_add(other);
    }

    return *this;
}

BigInt& BigInt::operator*=(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();

    auto new_limbs = std::vector<Limb>(a_size + b_size);

    for (std::size_t i = 0; i < b_size; ++i) {
        WLimb product = 0;

        for (std::size_t j = 0; j < a_size; ++j) {
            product = new_limbs[i + j] + static_cast<WLimb>(other.limbs[i]) * limbs[j] + product;
            new_limbs[i + j] = product;
            product >>= limb_bits;
        }
        
        new_limbs[a_size + i] = product;
    }

    limbs = std::move(new_limbs);
    sign *= other.sign;
    strip_leading_zeros();

    return *this;
}

BigInt& BigInt::operator/=(const BigInt& other) {
    return *this = divide(*this, other, nullptr);
}

BigInt& BigInt::operator%=(const BigInt& other) {
    (void)divide(*this, other, this);
    return *this;
}

BigInt& BigInt::operator<<=(const BigInt& other) {
    return *this <<= static_cast<std::uintmax_t>(other);
}

BigInt& BigInt::operator>>=(const BigInt& other) {
    return *this >>= static_cast<std::uintmax_t>(other);
}

BigInt& BigInt::operator&=(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();
    limbs.resize(std::max(a_size, b_size));

    bool signed_result = (sign & other.sign) < 0;

    bool a_carry = true;
    bool b_carry = true;
    bool c_carry = true;

    Limb b_limb;

    std::size_t i = 0;

    while (i < b_size) {
        b_limb = other.limbs[i];

        if (is_negative()) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
            limbs[i] = sum;
            a_carry = sum >> limb_bits;
        }

        if (other.is_negative()) {
            WLimb sum = static_cast<WLimb>(~b_limb) + b_carry;
            b_limb = sum;
            b_carry = sum >> limb_bits;
        }

        limbs[i] &= b_limb;

        if (signed_result) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
            limbs[i] = sum;
            c_carry = sum >> limb_bits;
        }

        ++i;
    }

    if (other.is_negative()) {
        while (i < a_size) {
            if (is_negative()) {
                WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
                limbs[i] = sum;
                a_carry = sum >> limb_bits;
            }

            b_limb = (limb_base - 1) + b_carry;
            b_carry = b_limb == 0;

            limbs[i] &= b_limb;

            if (signed_result) {
                WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
                limbs[i] = sum;
                c_carry = sum >> limb_bits;
            }

            ++i;
        }
    } else if (a_size > b_size) {
        limbs.resize(b_size);
    }

    sign &= other.sign;
    strip_leading_zeros();

    return *this;
}

BigInt& BigInt::operator^=(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();
    limbs.resize(std::max(a_size, b_size));

    bool signed_result = is_negative() != other.is_negative();

    bool a_carry = true;
    bool b_carry = true;
    bool c_carry = true;

    Limb b_limb;

    std::size_t i = 0;

    while (i < b_size) {
        b_limb = other.limbs[i];

        if (is_negative()) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
            limbs[i] = sum;
            a_carry = sum >> limb_bits;
        }

        if (other.is_negative()) {
            WLimb sum = static_cast<WLimb>(~b_limb) + b_carry;
            b_limb = sum;
            b_carry = sum >> limb_bits;
        }

        limbs[i] ^= b_limb;

        if (signed_result) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
            limbs[i] = sum;
            c_carry = sum >> limb_bits;
        }

        ++i;
    }

    b_limb = 0;

    while (i < a_size) {
        if (is_negative()) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
            limbs[i] = sum;
            a_carry = sum >> limb_bits;
        }

        if (other.is_negative()) {
            b_limb = (limb_base - 1) + b_carry;
            b_carry = b_limb == 0;
        }

        limbs[i] ^= b_limb;

        if (signed_result) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
            limbs[i] = sum;
            c_carry = sum >> limb_bits;
        }

        ++i;
    }

    sign = signed_result ? -1 : 1;
    strip_leading_zeros();

    return *this;
}

BigInt& BigInt::operator|=(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();
    limbs.resize(std::max(a_size, b_size));

    bool signed_result = (sign | other.sign) < 0;

    bool a_carry = true;
    bool b_carry = true;
    bool c_carry = true;

    Limb b_limb;

    std::size_t i = 0;

    while (i < b_size) {
        b_limb = other.limbs[i];

        if (is_negative()) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
            limbs[i] = sum;
            a_carry = sum >> limb_bits;
        }

        if (other.is_negative()) {
            WLimb sum = static_cast<WLimb>(~b_limb) + b_carry;
            b_limb = sum;
            b_carry = sum >> limb_bits;
        }

        limbs[i] |= b_limb;

        if (signed_result) {
            WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
            limbs[i] = sum;
            c_carry = sum >> limb_bits;
        }

        ++i;
    }

    if (other.is_negative()) {
        while (i < a_size) {
            if (is_negative()) {
                WLimb sum = static_cast<WLimb>(~limbs[i]) + a_carry;
                limbs[i] = sum;
                a_carry = sum >> limb_bits;
            }

            b_limb = (limb_base - 1) + b_carry;
            b_carry = b_limb == 0;

            limbs[i] |= b_limb;

            if (signed_result) {
                WLimb sum = static_cast<WLimb>(~limbs[i]) + c_carry;
                limbs[i] = sum;
                c_carry = sum >> limb_bits;
            }

            ++i;
        }
    }

    sign |= other.sign;

    return *this;
}

std::size_t BigInt::bit_length() const noexcept {
    return is_zero() ? 0 : std::bit_width(limbs.back()) + limb_bits * (limbs.size() - 1);
}

bool BigInt::is_negative() const noexcept {
    return sign < 0;
}

bool BigInt::is_zero() const noexcept {
    return sign == 0;
}

bool BigInt::is_positive() const noexcept {
    return sign > 0;
}

bool BigInt::is_even() const noexcept {
    return is_zero() ? true : (limbs.front() & 1) == 0;
}

bool BigInt::is_odd() const noexcept {
    return !is_even();
}

std::string BigInt::to_string(int base) const {
    if (base < 2 || base > 36) [[unlikely]] {
        throw std::invalid_argument("base must be >= 2 and <= 36");
    }

    if (is_zero()) [[unlikely]] {
        return "0";
    }

    if (std::has_single_bit<unsigned>(base)) {
        return to_power_of_2_base_string(base);
    }

    return to_non_power_of_2_base_string(base);
}

BigInt::operator bool() const noexcept {
    return !is_zero();
}

BigInt BigInt::divide(const BigInt& a, const BigInt& b, BigInt* r) {
    if (b.is_zero()) [[unlikely]] {
        throw std::invalid_argument("division by zero");
    }

    BigInt divisor = b;
    divisor.sign = 1;

    switch (BigInt::compare_magnitude(a, b)) {
    case -1:
        if (r != nullptr) {
            *r = a;
        }

        return BigInt();
    case 0:
        if (r != nullptr) {
            *r = BigInt();
        }

        return (a.sign * b.sign > 0) ? BigInt(1) : BigInt(-1);
    }

    BigInt quotient;
    quotient.sign = a.sign * b.sign;
    quotient.limbs.reserve(a.limbs.size());

    BigInt remainder;
    remainder.sign = 1;
    remainder.limbs.reserve(b.limbs.size());

    for (std::size_t i = a.limbs.size(); i-- > 0;) {
        WLimb low = 0;
        WLimb high = limb_base;

        remainder.limbs.insert(remainder.limbs.begin(), a.limbs[i]);
        remainder.sign = 1;

        while (low < high) {
            WLimb mid = low + (high - low) / 2;
            
            if (mid * divisor <= remainder) {
                low = mid + 1;
            } else {
                high = mid;
            }
        }

        Limb qdigit = low - 1;
        
        quotient.limbs.insert(quotient.limbs.begin(), qdigit);

        remainder -= qdigit * divisor;
    }

    if (r != nullptr) {
        remainder.sign = a.sign;
        *r = remainder;
    }
    
    quotient.strip_leading_zeros();
    return quotient;
}

int BigInt::compare_magnitude(const BigInt& a, const BigInt& b) noexcept {
    std::size_t a_size = a.limbs.size();
    std::size_t b_size = b.limbs.size();

    if (a_size != b_size) {
        return (a_size > b_size) - (a_size < b_size);
    }

    std::size_t i = a_size;
    while (i-- > 1 && a.limbs[i] == b.limbs[i]) {
        continue;
    }

    return (a.limbs[i] > b.limbs[i]) - (a.limbs[i] < b.limbs[i]);
}

void BigInt::parse_integer_magnitude(std::uintmax_t magnitude) {
    limbs.reserve((std::bit_width(magnitude) + limb_bits - 1) / limb_bits);

    while (magnitude != 0) {
        limbs.push_back(magnitude);
        magnitude >>= limb_bits;
    }
}

bool BigInt::parse_power_of_2_base_string(std::string_view string, unsigned base) {
    assert(!string.empty());
    assert(std::has_single_bit(base));

    int base_bits = std::countr_zero(base);
    std::size_t total_bits = std::bit_width(digit_value[string.front()]) + base_bits * (string.size() - 1);

    limbs.reserve((total_bits + limb_bits - 1) / limb_bits);

    auto it = string.rbegin();
    WLimb current_digit;

    WLimb accumulation = 0;
    int accumulated_bits = 0;

    // This loop builds the BigInt by starting at the least significant digit
    // in the string and reading each digit value as raw bits.
    // Starting at the least significant limb, it packs the string digits
    // into BigInt imbs and across them as appropriate.
    while (it != string.rend() && (current_digit = digit_value[*it]) < base) {
        accumulation |= current_digit << accumulated_bits;
        accumulated_bits += base_bits;

        if (accumulated_bits >= limb_bits) {
            limbs.push_back(accumulation);
            accumulation >>= limb_bits;
            accumulated_bits -= limb_bits;
        }

        ++it;
    }

    if (accumulated_bits != 0) {
        limbs.push_back(accumulation);
    }

    return it == string.rend();
}

bool BigInt::parse_non_power_of_2_base_string(std::string_view string, unsigned base) {
    assert(!string.empty());
    assert(!std::has_single_bit(base));

    limbs.reserve(std::ceil(std::log2(base) / std::log2(limb_base) * string.size()));

    auto it = string.begin();

    std::size_t limb_digits = max_digits_of_base[base];
    std::size_t leading_digits = string.size() % limb_digits;

    auto digit_group_end = it + ((leading_digits == 0) ? limb_digits : leading_digits);

    // This loop is an implementation of the classic string to integer algorithm.
    // It accumulates a group of digits into one single number before accumulating
    // the BigInt magnitude itself.
    int current_digit;
    WLimb accumulation = 0;
    while (it != string.end() && (current_digit = digit_value[*it]) < base) {
        accumulation = accumulation * base + current_digit;

        if (++it == digit_group_end) {
            for (std::size_t i = 0; i < limbs.size(); ++i) {
                accumulation += static_cast<WLimb>(limbs[i]) * max_power_of_base[base];
                limbs[i] = accumulation;
                accumulation >>= limb_bits;
            }

            if (accumulation != 0) {
                limbs.push_back(accumulation);
                accumulation = 0;
            }

            digit_group_end += limb_digits;
        }
    }

    return it == string.end();
}

void BigInt::destructive_add(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();

    if (a_size < b_size) {
        std::vector<Limb> new_limbs;
        new_limbs.reserve(b_size + 1);

        std::size_t i = 0;
        WLimb sum = 0;

        while (i < a_size) {
            sum = static_cast<WLimb>(limbs[i]) + other.limbs[i] + (sum >> limb_bits);
            new_limbs.push_back(sum);
            ++i;
        }

        bool carry = sum >> limb_bits;
        while (i < b_size) {
            new_limbs.push_back(other.limbs[i] + carry);
            carry = new_limbs.back() == 0;
            ++i;
        }

        if (carry) {
            new_limbs.push_back(1);
        }

        limbs = std::move(new_limbs);
    } else {
        std::size_t i = 0;
        WLimb sum = 0;

        while (i < b_size) {
            sum = static_cast<WLimb>(limbs[i]) + other.limbs[i] + (sum >> limb_bits);
            limbs[i++] = sum;
        }

        bool carry = sum >> limb_bits;
        while (i < a_size && carry) {
            carry = ++limbs[i++] == 0;
        }

        if (carry) {
            limbs.push_back(1);
        }
    }
}

void BigInt::destructive_subtract(const BigInt& other) {
    std::size_t a_size = limbs.size();
    std::size_t b_size = other.limbs.size();

    if (a_size < b_size) {
        std::vector<Limb> new_limbs;
        new_limbs.reserve(b_size);

        std::size_t i = 0;
        WSignedLimb diff = 0;

        while (i < a_size) {
            diff = static_cast<WSignedLimb>(other.limbs[i]) - limbs[i] + (diff >> limb_bits);
            new_limbs.push_back(diff);
            ++i;
        }

        bool borrow = diff >> limb_bits;
        while (i < b_size) {
            new_limbs.push_back(other.limbs[i] - borrow);
            borrow = new_limbs.back() == limb_base - 1;
            ++i;
        }

        limbs = std::move(new_limbs);
        sign = -sign;
    } else {
        const BigInt* a = this;
        const BigInt* b = &other;

        int cmp = compare_magnitude(*this, other);
        if (cmp < 0) {
            sign = -sign;
            a = &other;
            b = this;
        } else if (cmp == 0) {
            *this = BigInt();
            return;
        }

        std::size_t i = 0;
        WSignedLimb diff = 0;

        while (i < b_size) {
            diff = static_cast<WSignedLimb>(a->limbs[i]) - b->limbs[i] + (diff >> limb_bits);
            limbs[i++] = diff;
        }

        bool borrow = diff >> limb_bits;
        while (i < a_size && borrow) {
            borrow = --limbs[i++] == limb_base - 1;
        }
    }

    strip_leading_zeros();
}

void BigInt::destructive_multiply(Limb small_int) {
    WLimb product = 0;
    for (std::size_t i = 0; i < limbs.size(); ++i) {
        product = static_cast<WLimb>(limbs[i]) * small_int + product;
        limbs[i] = product;
        product >>= limb_bits;
    }

    if (product != 0) {
        limbs.push_back(product);
    }
}

void BigInt::increment_magnitude() {
    std::size_t i = 0;
    bool carry = ++limbs[i++] == 0;
    while (i < limbs.size() && carry) {
        carry = ++limbs[i++] == 0;
    }

    if (carry) {
        limbs.push_back(1);
    }
}

void BigInt::decrement_magnitude() {
    std::size_t i = 0;
    bool borrow = --limbs[i++] == limb_base - 1;
    while (i < limbs.size() && borrow) {
        borrow = --limbs[i++] == limb_base - 1;
    }

    if (limbs.back() == 0) {
        limbs.pop_back();
    }
}

std::size_t BigInt::size_in_base(unsigned base) const noexcept {
    assert(base >= 2 && base <= 36);

    if (is_zero()) [[unlikely]] {
        return 1;
    }

    if (std::has_single_bit(base)) {
        int base_bits = std::countr_zero(base);
        return (bit_length() + base_bits - 1) / base_bits;
    }

    return std::ceil(bit_length() / std::log2(base));
}

std::string BigInt::to_power_of_2_base_string(unsigned base) const {
    assert(std::has_single_bit(base));
    assert(base >= 2 && base <= 36);

    bool is_signed = is_negative();

    std::string result;
    result.resize_and_overwrite(size_in_base(base) + is_signed, [this, base, is_signed](char* data, std::size_t n) {
        int base_bits = std::countr_zero(base);

        WLimb accumulation = limbs.front();
        int accumulated_bits = limb_bits;

        for (std::size_t i = n, j = 0; i-- > is_signed;) {
            if (accumulated_bits < base_bits) {
                accumulation |= static_cast<WLimb>(limbs[++j]) << accumulated_bits;
                accumulated_bits += limb_bits;
            }

            data[i] = digit_char[accumulation & (base - 1)];
            accumulation >>= base_bits;
            accumulated_bits -= base_bits;
        }

        if (is_signed) {
            *data = '-';
        }

        return n;
    });

    return result;
}

std::string BigInt::to_non_power_of_2_base_string(unsigned base) const {
    assert(!std::has_single_bit(base));
    assert(base >= 2 && base <= 36);

    std::vector<Limb> remainders;
    remainders.reserve((size_in_base(base) + max_digits_of_base[base] - 1) / max_digits_of_base[base]);

    BigInt copy = *this;
    while (!copy.is_zero()) {
        WLimb remainder = 0;

        for (std::size_t i = copy.limbs.size(); i-- > 0;) {
            remainder = remainder * limb_base + copy.limbs[i];
            copy.limbs[i] = remainder / max_power_of_base[base];
            remainder %= max_power_of_base[base];
        }

        copy.strip_leading_zeros();

        remainders.push_back(remainder);
    }

    bool is_signed = is_negative();

    std::size_t length = [&remainders, base, is_signed] {
        std::size_t leading_length = 0;

        WLimb remainder = remainders.back();
        while (remainder > 0) {
            ++leading_length;
            remainder /= base;
        }

        return leading_length + max_digits_of_base[base] * (remainders.size() - 1) + is_signed;
    }();

    std::string result;
    result.resize_and_overwrite(length, [is_signed, &remainders, base](char* data, std::size_t n) {
        Limb remainder = remainders.front();
        int digits_added = 0;

        for (std::size_t i = n, j = 0; i-- > is_signed;) {
            if (digits_added == max_digits_of_base[base]) {
                remainder = remainders[++j];
                digits_added = 0;
            }

            data[i] = digit_char[remainder % base];
            remainder /= base;
            ++digits_added;
        }

        if (is_signed) {
            *data = '-';
        }

        return n;
    });

    return result;
}

void BigInt::strip_leading_zeros() noexcept {
    while (!limbs.empty() && limbs.back() == 0) {
        limbs.pop_back();
    }

    if (limbs.empty()) {
        sign = 0;
    }
}