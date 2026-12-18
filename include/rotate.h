#pragma once

#include "hittable.h"
#include "rtutil.h"

// rotate v about the x (0), y (1) or z (2) axis by `angle` radians
inline vec3 rotate_about_axis(const vec3& v, int axis, double angle) {
    int b = (axis + 1) % 3;
    int c = (axis + 2) % 3;
    double cs = std::cos(angle);
    double sn = std::sin(angle);

    vec3 out = v;
    out[b] = cs * v[b] - sn * v[c];
    out[c] = sn * v[b] + cs * v[c];
    return out;
}

// turns an object about an axis-aligned line through `pivot`. The angle goes
// from angle0 to angle1 (degrees) as ray time goes from 0 to 1
class rotate_over_time : public hittable {
public:
    rotate_over_time(shared_ptr<hittable> object, int axis, const point3& pivot,
                     double angle0, double angle1)
        : object(object), axis(axis), pivot(pivot), angle0(angle0), angle1(angle1)
    {
        // The box has to cover every angle the object passes through. Any point
        // stays the same distance from the axis while it turns, so a box that
        // reaches that far out on both perpendicular sides is always big enough.
        aabb box = object->bounding_box();

        double far_sq = 0;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    point3 corner(i ? box.maximum.x() : box.minimum.x(),
                                  j ? box.maximum.y() : box.minimum.y(),
                                  k ? box.maximum.z() : box.minimum.z());
                    vec3 d = corner - pivot;
                    d[axis] = 0;
                    far_sq = std::fmax(far_sq, d.length_squared());
                }
            }
        }
        double reach = std::sqrt(far_sq);

        point3 lo, hi;
        for (int a = 0; a < 3; a++) {
            if (a == axis) {
                lo[a] = box.minimum[a];
                hi[a] = box.maximum[a];
            } else {
                lo[a] = pivot[a] - reach;
                hi[a] = pivot[a] + reach;
            }
        }
        bbox = aabb(lo, hi);
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        double angle = degrees_to_radians(angle0 + (angle1 - angle0) * r.time());

        // instead of moving the object, move the ray the opposite way
        point3 local_origin = pivot + rotate_about_axis(r.origin() - pivot, axis, -angle);
        vec3 local_dir = rotate_about_axis(r.direction(), axis, -angle);
        ray local_ray(local_origin, local_dir, r.time());

        if (!object->hit(local_ray, t_min, t_max, rec))
            return false;

        // carry the hit back into world space
        rec.p = pivot + rotate_about_axis(rec.p - pivot, axis, angle);
        rec.normal = rotate_about_axis(rec.normal, axis, angle);
        return true;
    }

    aabb bounding_box() const override { return bbox; }

private:
    shared_ptr<hittable> object;
    int axis;
    point3 pivot;
    double angle0, angle1;
    aabb bbox;
};