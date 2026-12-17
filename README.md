# BigInt
This library is an implementation of arbitrary size integers. Values are represented in base 2^32 and all operators for integers are overloaded for the BigInt class. The class also supports conversion to and from strings for the bases 2 to 36.

# Constructors
| Signature | Description |
| :--- | :--- |
| BigInt() | Default constructor, constructs a BigInt with a value of zero |
| template<std::integral Integer> BigInt(Integer value) | Constructs a BigInt from an integer value, with handling for the case of min signed integer values |
| template<std::floating_point Float> explicit BigInt(Float value) | Constructs a BigInt from a floating point number |
| explicit BigInt(std::string_view string, int base = 10) | Constructs a BigInt from a string like type, supports bases 2 to 36 |

# Example Code
```cpp
#include <bigint.hpp>
#include <iostream>
#include <limits>

int main() {
    BigInt zero;
    std::cout << zero << '\n';

    auto large1 = BigInt("123567101113141517192122232629303133343537383941424346475153");
    std::cout << large1 << '\n';

    std::cout << BigInt("0xdeadbeef", 0).to_string(16) << '\n';
    std::cout << BigInt("deadbeef", 16).to_string(16) << '\n';

    auto large2 = BigInt("1BDI5DC5DC3CBHF46H5606H20I3G", 19);
    std::cout << large2 << '\n';

    std::cout << large1 / large2 << '\n';
    std::cout << BigInt(std::numeric_limits<int>::min()) - BigInt("-1432042149235532516768443674763576382904") << '\n';

    auto large3 = (BigInt(1) << 128) - 1;
    std::cout << large3 << '\n';

    std::cout << ((BigInt(1) << 64) - 1 << 64 & large3).to_string(2) << '\n';
    
    return 0;
}
```
