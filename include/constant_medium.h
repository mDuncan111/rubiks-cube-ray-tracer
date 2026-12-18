
#pragma once

#include "hittable_list.h"
#include "material.h"

#include <cmath>

// A constant-density volume inside a closed shape
class constant_medium : public hittable {
public:
    constant_medium(shared_ptr<hittable> boundary, double density, const color& albedo)
        : boundary(boundary),
          neg_inv_density(-1.0 / density),
          phase_function(make_shared<isotropic>(albedo)) {}

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        hit_record rec1, rec2;

        // Find where the ray enters and leaves the volume
        if (!boundary->hit(r, -infinity, infinity, rec1))
            return false;

        if (!boundary->hit(r, rec1.t + 0.0001, infinity, rec2))
            return false;

        double start = std::fmax(rec1.t, t_min);
        double end = std::fmin(rec2.t, t_max);

        if (start >= end)
            return false;

        if (start < 0)
            start = 0;

        double ray_length = r.direction().length();
        if (ray_length <= 0)
            return false;

        double distance_inside = (end - start) * ray_length;

        // Randomly choose how far light travels before scattering
        double u = std::fmax(random_double(), 1e-12);
        double hit_distance = neg_inv_density * std::log(u);

        if (hit_distance > distance_inside)
            return false;

        rec.t = start + hit_distance / ray_length;
        rec.p = r.at(rec.t);

        // A scattering event inside the volume has no surface normal
        rec.normal = vec3(1, 0, 0);
        rec.front_face = true;
        rec.mat = phase_function;
        rec.u = 0;
        rec.v = 0;

        return true;
    }

    aabb bounding_box() const override {
        return boundary->bounding_box();
    }

private:
    shared_ptr<hittable> boundary;
    double neg_inv_density;
    shared_ptr<material> phase_function;
};
