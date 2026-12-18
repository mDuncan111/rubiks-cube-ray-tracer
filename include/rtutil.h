#pragma once

#include <cstdlib>
#include <functional>
#include <limits>
#include <random>
#include <thread>

const double infinity = std::numeric_limits<double>::infinity();
const double pi = 3.1415926535897932385;

inline double degrees_to_radians(double degrees) {
    return degrees * pi / 180.0;
}

// one generator per thread, seeded differently so threads don't repeat each other
inline std::mt19937& thread_rng() {
    static thread_local std::mt19937 gen(
        std::random_device{}() ^
        unsigned(std::hash<std::thread::id>{}(std::this_thread::get_id())));
    return gen;
}

inline double random_double() {
    // [0,1)
    static thread_local std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(thread_rng());
}

inline double random_double(double min, double max) {
    return min + (max - min) * random_double();
}

inline int random_int(int min, int max) {
    // inclusive on both ends
    return int(random_double(min, max + 1));
}