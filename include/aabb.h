#pragma once

#include "ray.h"
#include "rtutil.h"

class aabb {
public:
    point3 minimum, maximum;

    // empty box: any real box merged with it just becomes that box
    aabb()
        : minimum(infinity, infinity, infinity),
          maximum(-infinity, -infinity, -infinity) {}

    aabb(const point3& a, const point3& b) {
        for (int i = 0; i < 3; i++) {
            minimum[i] = std::fmin(a[i], b[i]);
            maximum[i] = std::fmax(a[i], b[i]);
        }
        pad();
    }

    // smallest box containing both
    aabb(const aabb& a, const aabb& b) {
        for (int i = 0; i < 3; i++) {
            minimum[i] = std::fmin(a.minimum[i], b.minimum[i]);
            maximum[i] = std::fmax(a.maximum[i], b.maximum[i]);
        }
    }

    // slab test: find where the ray is inside each axis's slab, and
    // check that the three overlap
    bool hit(const ray& r, double t_min, double t_max) const {
        for (int a = 0; a < 3; a++) {
            double inv_d = 1.0 / r.direction()[a];
            double t0 = (minimum[a] - r.origin()[a]) * inv_d;
            double t1 = (maximum[a] - r.origin()[a]) * inv_d;
            if (inv_d < 0)
                std::swap(t0, t1);

            if (t0 > t_min) t_min = t0;
            if (t1 < t_max) t_max = t1;
            if (t_max <= t_min)
                return false;
        }
        return true;
    }

    int longest_axis() const {
        double dx = maximum.x() - minimum.x();
        double dy = maximum.y() - minimum.y();
        double dz = maximum.z() - minimum.z();
        if (dx > dy && dx > dz) return 0;
        return (dy > dz) ? 1 : 2;
    }

private:
    // a flat triangle or quad has zero thickness on one axis, which would
    // make the slab test miss it, so give every axis a tiny minimum size
    void pad() {
        const double delta = 1e-4;
        for (int i = 0; i < 3; i++) {
            if (maximum[i] - minimum[i] < delta) {
                minimum[i] -= delta / 2;
                maximum[i] += delta / 2;
            }
        }
    }
};