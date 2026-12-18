#pragma once

#include "aabb.h"
#include "ray.h"

#include <memory>
using std::shared_ptr;

class material;

struct hit_record {
    point3 p;
    vec3 normal;
    double t;
    double u;
    double v;
    bool front_face;
    shared_ptr<material> mat;

    void set_face_normal(const ray& r, const vec3& outward_normal) {
        front_face = dot(r.direction(), outward_normal) < 0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

class hittable {
public:
    virtual ~hittable() = default;
    virtual bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const = 0;
    virtual aabb bounding_box() const = 0;

    // for objects used as lights: how likely is it that sampling toward this
    // object from `origin` produces `direction`, and a direction that hits it
    virtual double pdf_value(const point3& origin, const vec3& direction) const { return 0.0; }
    virtual vec3 random(const point3& origin) const { return vec3(1, 0, 0); }
};