#pragma once

#include <boost/multiprecision/cpp_int.hpp>
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

namespace mdh {
using boost::multiprecision::cpp_int;

inline uint64_t multiply_mod64(uint64_t a, uint64_t b, uint64_t mod) {
    return static_cast<uint64_t>((static_cast<__uint128_t>(a) * b) % mod);
}
inline uint64_t power_mod64(uint64_t base, uint64_t exponent, uint64_t mod) {
    uint64_t result = 1;
    while (exponent) {
        if (exponent & 1) result = multiply_mod64(result, base, mod);
        base = multiply_mod64(base, base, mod);
        exponent >>= 1;
    }
    return result;
}
// Deterministic Miller-Rabin for every unsigned 64-bit integer.
inline bool prime64(uint64_t n) {
    if (n < 2) return false;
    const uint64_t small[] = {2,3,5,7,11,13,17,19,23,29,31,37};
    for (uint64_t p : small) if (n % p == 0) return n == p;
    uint64_t d = n - 1;
    unsigned s = 0;
    while ((d & 1) == 0) { d >>= 1; ++s; }
    const uint64_t bases[] = {2ULL,325ULL,9375ULL,28178ULL,450775ULL,9780504ULL,1795265022ULL};
    for (uint64_t base : bases) {
        if (base % n == 0) continue;
        uint64_t x = power_mod64(base % n, d, n);
        if (x == 1 || x == n - 1) continue;
        bool passed = false;
        for (unsigned r = 1; r < s; ++r) {
            x = multiply_mod64(x, x, n);
            if (x == n - 1) { passed = true; break; }
        }
        if (!passed) return false;
    }
    return true;
}
inline uint64_t divisor_sum(uint64_t n) {
    if (n <= 1) return 0;
    uint64_t sum = 1;
    for (uint64_t d = 2; d <= n / d; ++d) if (n % d == 0) {
        uint64_t q = n / d;
        if (sum > UINT64_MAX - d) return UINT64_MAX;
        sum += d;
        if (q != d) {
            if (sum > UINT64_MAX - q) return UINT64_MAX;
            sum += q;
        }
    }
    return sum;
}
inline uint64_t divisor_count(uint64_t n) {
    uint64_t count = 0;
    for (uint64_t d = 1; d <= n / d; ++d)
        if (n % d == 0) count += (d == n / d ? 1 : 2);
    return count;
}
inline unsigned digit_sum(uint64_t n) {
    unsigned s = 0;
    while (n) { s += static_cast<unsigned>(n % 10); n /= 10; }
    return s;
}
inline bool palindrome(uint64_t n) {
    uint64_t x = n, r = 0;
    while (x) { if (r > (UINT64_MAX - x % 10) / 10) return false; r = r * 10 + x % 10; x /= 10; }
    return r == n;
}
inline cpp_int factorial(unsigned n) {
    cpp_int x = 1;
    for (unsigned i = 2; i <= n; ++i) x *= i;
    return x;
}
inline cpp_int fib(unsigned n) {
    cpp_int a = 0, b = 1;
    for (unsigned i = 0; i < n; ++i) { cpp_int c = a + b; a = b; b = c; }
    return a;
}
inline cpp_int lucas(unsigned n) {
    cpp_int a = 2, b = 1;
    for (unsigned i = 0; i < n; ++i) { cpp_int c = a + b; a = b; b = c; }
    return a;
}
inline cpp_int central_binomial(unsigned n) {
    cpp_int x = 1;
    for (unsigned i = 1; i <= n; ++i) { x *= (n + i); x /= i; }
    return x;
}
inline bool fits_u64(const cpp_int& x, uint64_t& out) {
    if (x < 0 || x > std::numeric_limits<uint64_t>::max()) return false;
    out = x.convert_to<uint64_t>(); return true;
}
inline bool squarefree(uint64_t n) {
    for (uint64_t p = 2; p <= n / p; ++p)
        if (n % (p * p) == 0) return false;
    return true;
}
inline bool powerful(uint64_t n) {
    for (uint64_t p = 2; p <= n / p; ++p) if (n % p == 0) {
        if (n % (p * p) != 0) return false;
        while (n % p == 0) n /= p;
    }
    return true;
}
inline bool smooth5(uint64_t n) {
    for (uint64_t p : {2ULL,3ULL,5ULL}) while (n % p == 0) n /= p;
    return n == 1;
}
inline cpp_int parse_decimal(const std::string& s) {
    cpp_int value = 0;
    for (char ch : s) {
        if (ch < '0' || ch > '9') return 0;
        value *= 10;
        value += ch - '0';
    }
    return value;
}
inline bool kaprekar(uint64_t n) {
    if (n == 1) return true;
    cpp_int sq = cpp_int(n) * n;
    std::string s = sq.convert_to<std::string>();
    for (std::size_t i = 1; i < s.size(); ++i) {
        cpp_int a = parse_decimal(s.substr(0, i));
        cpp_int b = parse_decimal(s.substr(i));
        if (b != 0 && a + b == n) return true;
    }
    return false;
}
inline bool is_egyptian_target(uint64_t n) { return n > 0; }

inline int run(const std::string& id, const std::string& name, int argc, char** argv) {
    namespace fs = std::filesystem;
    fs::create_directories("checkpoints");
    fs::create_directories("status");
    uint64_t steps = 25;
    if (argc > 1) {
        try { steps = std::stoull(argv[1]); }
        catch (...) { std::cerr << "Invalid step count.\n"; return 1; }
    }
    if (steps == 0) { std::cerr << "Step count must be positive.\n"; return 1; }

    const std::string checkpoint = "checkpoints/" + id + ".dat";
    const std::string status = "status/" + id + ".json";
    uint64_t n = 0, bestScore = 0, bestDenominator = 1;
    std::string latest = "0";
    {
        std::ifstream in(checkpoint);
        if (in) {
            if (!(in >> n >> bestScore >> latest)) {
                std::cerr << "Checkpoint is corrupted for " << id << ".\n";
                return 1;
            }
            // Older checkpoints have only three fields.
            if (!(in >> bestDenominator)) bestDenominator = 1;
        }
    }

    uint64_t found = 0;
    std::string note = "Exact integer sequence/search; bounded to uint64_t for property tests.";
    for (uint64_t step = 0; step < steps; ++step) {
        if (n == UINT64_MAX) break;
        ++n;
        cpp_int v = 0;
        bool accept = true;
        uint64_t u = n;

        if (id == "powers3") { if(n>100000){--n;break;} v = 1; for (uint64_t i=0;i<n;++i) v*=3; }
        else if (id == "squares") v = cpp_int(n) * n;
        else if (id == "cubes") v = cpp_int(n) * n * n;
        else if (id == "triangular") v = cpp_int(n) * (n + 1) / 2;
        else if (id == "pentagonal") v = cpp_int(n) * (3*n - 1) / 2;
        else if (id == "polygonal") v = cpp_int(n) * (2*n - 1); // hexagonal numbers
        else if (id == "factorial") { if (n > 10000) { --n; break; } v = factorial(static_cast<unsigned>(n)); }
        else if (id == "catalan") { if (n > 10000) { --n; break; } v = central_binomial(static_cast<unsigned>(n)) / (n + 1); }
        else if (id == "pell") { cpp_int a=0,b=1; for(uint64_t i=0;i<n;++i){cpp_int c=2*b+a;a=b;b=c;} v=a; }
        else if (id == "mersenne") { if (!prime64(n) || n > 1000000) accept=false; else v=(cpp_int(1)<<static_cast<unsigned>(n))-1; }
        else if (id == "fermat") { if (n > 15) { --n; break; } v=(cpp_int(1) << (1ULL<<n))+1; }
        else if (id == "twin") { accept = n >= 3 && prime64(n) && prime64(n+2); v = n; }
        else if (id == "sophie_germain") { accept = prime64(n) && n <= (UINT64_MAX-1)/2 && prime64(2*n+1); v=n; }
        else if (id == "safe_prime") { accept = prime64(n) && n <= (UINT64_MAX-1)/2 && prime64(2*n+1); v=2*n+1; }
        else if (id == "factorial_pm1") { if(n>5000){--n;break;} v=factorial(static_cast<unsigned>(n))+1; note="n! + 1 candidate sequence; primality is not asserted for arbitrary-size values."; }
        else if (id == "primorial_pm1") { cpp_int p=1; for(uint64_t k=2;k<=n;++k) if(prime64(k)) p*=k; v=p+1; }
        else if (id == "cullen") { if(n>1000000){--n;break;} v=cpp_int(n)*(cpp_int(1)<<static_cast<unsigned>(n))+1; }
        else if (id == "woodall") { if(n>1000000){--n;break;} v=cpp_int(n)*(cpp_int(1)<<static_cast<unsigned>(n))-1; }
        else if (id == "repunit") { if(n>10000){--n;break;} v=1; for(uint64_t k=1;k<n;++k) v=v*10+1; }
        else if (id == "fibonacci_prime") { if(n>92){--n;break;} v=fib(static_cast<unsigned>(n)); accept=fits_u64(v,u)&&prime64(u); }
        else if (id == "lucas_prime") { if(n>90){--n;break;} v=lucas(static_cast<unsigned>(n)); accept=fits_u64(v,u)&&prime64(u); }
        else if (id == "pal_prime") { accept=palindrome(n)&&prime64(n); v=n; }
        else if (id == "gaussian_prime") { accept=(n==2)||(prime64(n)&&n%4==3); v=n; note="Rational primes that remain prime in the Gaussian integers (2 or p ≡ 3 mod 4)."; }
        else if (id == "perfect") { accept=false; if(n>=2 && n<=31 && prime64(n)){ uint64_t m=(uint64_t(1)<<n)-1; if(prime64(m)){ v=(cpp_int(1)<<(n-1))*m; accept=true; } } if(!accept) v=n; note="Euclid–Euler perfect numbers from prime exponents up to 31; larger exponents need a stronger primality engine."; }
        else if (id == "deficient") { uint64_t s=divisor_sum(n); accept=s<n; v=n; }
        else if (id == "squarefree") { accept=squarefree(n); v=n; }
        else if (id == "powerful") { accept=powerful(n); v=n; }
        else if (id == "smooth") { accept=smooth5(n); v=n; }
        else if (id == "highly_composite") { uint64_t score=divisor_count(n); accept=score>bestScore; if(accept) bestScore=score; v=n; note="Record-holders for the number of positive divisors."; }
        else if (id == "highly_abundant") { uint64_t proper=divisor_sum(n); uint64_t score=(proper>UINT64_MAX-n)?UINT64_MAX:proper+n; accept=score>bestScore; if(accept) bestScore=score; v=n; note="Record-holders for the sum of all positive divisors (highly abundant numbers)."; }
        else if (id == "colossally_abundant") { uint64_t proper=divisor_sum(n); uint64_t sigma=(proper>UINT64_MAX-n)?UINT64_MAX:proper+n; accept=cpp_int(sigma)*bestDenominator > cpp_int(bestScore)*n; if(accept){bestScore=sigma;bestDenominator=n;} v=n; note="Record-holders for sigma(n)/n (superabundant numbers); this is not the stricter colossally-abundant property."; }
        else if (id == "harshad") { unsigned s=digit_sum(n); accept=s && n%s==0; v=n; }
        else if (id == "palindrome") { accept=palindrome(n); v=n; }
        else if (id == "kaprekar") { accept=kaprekar(n); v=n; }
        else if (id == "evil" || id == "odious") { unsigned ones=0; for(uint64_t x=n;x;x>>=1) ones+=x&1; accept=(id=="evil")?(ones%2==0):(ones%2==1); v=n; }
        else if (id == "pythagorean") { uint64_t x=n; accept=false; for(uint64_t p=2;p<=x/p;++p){ if(x%p==0){ if(p%4==1) accept=true; do{x/=p;}while(x%p==0); } } if(x>1 && x%4==1) accept=true; v=n; note="Hypotenuse values of integer Pythagorean triples; detected by the sum-of-two-squares prime-factor criterion."; }
        else if (id == "egyptian") { v=1; latest="1/"+std::to_string(n); accept=true; note="Unit fraction 1/n; this family records exact Egyptian unit fractions, not a prime search."; }
        else if (id == "partitions") { if(n>500){--n;break;} std::vector<cpp_int> p(n+1); p[0]=1; for(uint64_t x=1;x<=n;++x) for(uint64_t k=1;;++k){uint64_t g1=k*(3*k-1)/2,g2=k*(3*k+1)/2;if(g1>x)break;int sign=(k%2)?1:-1;p[x]+=sign*p[x-g1];if(g2<=x)p[x]+=sign*p[x-g2];} v=p[n]; }
        else if (id == "continued_fraction") { cpp_int p0=0,p1=1,q0=1,q1=0; for(uint64_t i=0;i<n;++i){cpp_int p=2*p1+p0,q=2*q1+q0;p0=p1;p1=p;q0=q1;q1=q;} v=p1; latest=p1.convert_to<std::string>()+"/"+q1.convert_to<std::string>(); note="Numerators of convergents to sqrt(2); status value is numerator/denominator."; }
        else if (id == "binomial") { if(n>100000){--n;break;} v=central_binomial(static_cast<unsigned>(n)); }
        else { std::cerr << "Unknown family: " << id << "\n"; return 2; }

        if (accept) {
            if (id != "egyptian" && id != "continued_fraction") latest = v.convert_to<std::string>();
            ++found;
            std::cout << "FOUND " << name << " at index " << n << ": " << latest << "\n";
        }
    }

    {
        std::ofstream out(checkpoint + ".tmp");
        if (!out) { std::cerr << "Cannot write checkpoint.\n"; return 1; }
        out << n << " " << bestScore << " " << latest << " " << bestDenominator << "\n";
        out.close();
        if (!out || std::rename((checkpoint+".tmp").c_str(), checkpoint.c_str()) != 0) {
            std::cerr << "Cannot replace checkpoint.\n"; return 1;
        }
    }
    {
        std::ofstream out(status + ".tmp");
        if (!out) { std::cerr << "Cannot write status.\n"; return 1; }
        out << "{\n"
            << "  \"family\": \"" << id << "\",\n"
            << "  \"name\": \"" << name << "\",\n"
            << "  \"index\": " << n << ",\n"
            << "  \"value\": \"" << latest << "\",\n"
            << "  \"digits\": " << latest.size() << ",\n"
            << "  \"matches_found_this_run\": " << found << ",\n"
            << "  \"note\": \"" << note << "\",\n"
            << "  \"updated_at_utc\": " << static_cast<unsigned long long>(std::time(nullptr)) << "\n"
            << "}\n";
        out.close();
        if (!out || std::rename((status+".tmp").c_str(), status.c_str()) != 0) {
            std::cerr << "Cannot replace status.\n"; return 1;
        }
    }
    std::cout << "Completed " << name << " through index " << n << ". Found " << found << " result(s).\n";
    return 0;
}
} // namespace mdh
