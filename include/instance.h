#pragma once

#include "hittable.h"

// Puts a shared object somewhere else in the scene without copying it. The
// transform is a rotation followed by a translation. The rotation is given as
// where the x, y and z axes end up (the columns of its matrix)
class instance : public hittable {
public:
    instance(shared_ptr<hittable> object, const vec3& col_x, const vec3& col_y,
             const vec3& col_z, const vec3& offset)
        : object(object), cx(col_x), cy(col_y), cz(col_z), offset(offset)
    {
        // new box: move all 8 corners of the original, then wrap them
        aabb box = object->bounding_box();

        point3 lo(infinity, infinity, infinity);
        point3 hi(-infinity, -infinity, -infinity);

        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    point3 corner(i ? box.maximum.x() : box.minimum.x(),
                                  j ? box.maximum.y() : box.minimum.y(),
                                  k ? box.maximum.z() : box.minimum.z());
                    point3 moved = to_world(corner) + offset;

                    for (int a = 0; a < 3; a++) {
                        lo[a] = std::fmin(lo[a], moved[a]);
                        hi[a] = std::fmax(hi[a], moved[a]);
                    }
                }
            }
        }
        bbox = aabb(lo, hi);
    }

    // translation only
    instance(shared_ptr<hittable> object, const vec3& offset)
        : instance(object, vec3(1, 0, 0), vec3(0, 1, 0), vec3(0, 0, 1), offset) {}

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        // move the ray into the object's own space
        point3 local_origin = to_local(r.origin() - offset);
        vec3 local_dir = to_local(r.direction());
        ray local_ray(local_origin, local_dir, r.time());

        if (!object->hit(local_ray, t_min, t_max, rec))
            return false;

        // and carry the hit back out. The direction was never scaled, so t is
        // already correct in world space
        rec.p = to_world(rec.p) + offset;
        rec.normal = to_world(rec.normal);
        return true;
    }

    aabb bounding_box() const override { return bbox; }

private:
    shared_ptr<hittable> object;
    vec3 cx, cy, cz;
    vec3 offset;
    aabb bbox;

    // the rotation's inverse is its transpose
    vec3 to_local(const vec3& v) const {
        return vec3(dot(cx, v), dot(cy, v), dot(cz, v));
    }

    vec3 to_world(const vec3& v) const {
        return v[0] * cx + v[1] * cy + v[2] * cz;
    }
};

// a rotation that turns the +z axis into the direction n, returned as the
// three columns the instance constructor wants
inline void rotation_taking_z_to(const vec3& n, vec3& cx, vec3& cy, vec3& cz) {
    cz = unit_vector(n);
    vec3 a = (std::fabs(cz.x()) > 0.9) ? vec3(0, 1, 0) : vec3(1, 0, 0);
    cx = unit_vector(cross(a, cz));
    cy = cross(cz, cx);
}