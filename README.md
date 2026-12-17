# BigInt
This library provides a class called BigInt. It is an implementation of arbitrary sized integers. The values represented by this class can be large as you want (or at least as large as your computer's memory allows). Please note that this library is mostly for demonstration; e.g. the implementation multiplication and division are naive since they are simple grade school algorithms.

# Features
- Theoretically unbounded integer arithmetic
- Conversion of BigInts to and from primitive integers
- Conversion of BigInts to and from floating point numbers
- Conversion of BigInts to and from strings for bases 2 to 36
- All arithmetic operators for integers are overloaded
- All bitwise operators are overloaded and are performed as if BigInt was in two's complement
- All comparison operators are overloaded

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

### Expected Output
```
0
123567101113141517192122232629303133343537383941424346475153
deadbeef
deadbeef
54353249062348641253247659012343253
2273407813604622402597451
1432042149235532516768443674761428899256
340282366920938463463374607431768211455
11111111111111111111111111111111111111111111111111111111111111110000000000000000000000000000000000000000000000000000000000000000
```
