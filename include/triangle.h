#pragma once

#include "hittable.h"
#include "vec3.h"

struct tex_coord {
    double u, v;
};

class triangle : public hittable {
public:
    // no uvs given: stretch the whole texture across the triangle
    triangle(const point3& v0, const point3& v1, const point3& v2, shared_ptr<material> mat)
        : triangle(v0, v1, v2, tex_coord{0, 0}, tex_coord{1, 0}, tex_coord{0, 1}, mat) {}

    // flat shaded, with uvs
    triangle(const point3& v0, const point3& v1, const point3& v2,
             tex_coord uv0, tex_coord uv1, tex_coord uv2, shared_ptr<material> mat)
        : v0(v0), v1(v1), v2(v2), uv0(uv0), uv1(uv1), uv2(uv2), mat(mat),
          bbox(make_bbox(v0, v1, v2)) {}

    // smooth shaded: one normal per vertex
    triangle(const point3& v0, const point3& v1, const point3& v2,
             tex_coord uv0, tex_coord uv1, tex_coord uv2,
             const vec3& n0, const vec3& n1, const vec3& n2, shared_ptr<material> mat)
        : v0(v0), v1(v1), v2(v2), uv0(uv0), uv1(uv1), uv2(uv2),
          n0(n0), n1(n1), n2(n2), smooth(true), mat(mat),
          bbox(make_bbox(v0, v1, v2)) {}

    aabb bounding_box() const override { return bbox; }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        const double eps = 1e-8;

        vec3 edge1 = v1 - v0;
        vec3 edge2 = v2 - v0;
        vec3 pvec = cross(r.direction(), edge2);
        double det = dot(edge1, pvec);

        if (std::fabs(det) < eps)
            return false;

        double inv_det = 1.0 / det;

        vec3 tvec = r.origin() - v0;
        double b1 = dot(tvec, pvec) * inv_det;
        if (b1 < 0.0 || b1 > 1.0)
            return false;

        vec3 qvec = cross(tvec, edge1);
        double b2 = dot(r.direction(), qvec) * inv_det;
        if (b2 < 0.0 || b1 + b2 > 1.0)
            return false;

        double t = dot(edge2, qvec) * inv_det;
        if (t <= t_min || t >= t_max)
            return false;

        double b0 = 1.0 - b1 - b2;

        rec.t = t;
        rec.p = r.at(t);

        // front/back is decided by the real geometry, so a smoothed normal
        // near a silhouette can't flip it by accident
        rec.set_face_normal(r, unit_vector(cross(edge1, edge2)));
        if (smooth) {
            vec3 shading = unit_vector(b0 * n0 + b1 * n1 + b2 * n2);
            rec.normal = rec.front_face ? shading : -shading;
        }

        rec.u = b0 * uv0.u + b1 * uv1.u + b2 * uv2.u;
        rec.v = b0 * uv0.v + b1 * uv1.v + b2 * uv2.v;
        rec.mat = mat;

        return true;
    }

private:
    point3 v0, v1, v2;
    tex_coord uv0, uv1, uv2;
    vec3 n0, n1, n2;
    bool smooth = false;
    shared_ptr<material> mat;
        aabb bbox;

    static aabb make_bbox(const point3& a, const point3& b, const point3& c) {
        point3 lo(std::fmin(a.x(), std::fmin(b.x(), c.x())),
                  std::fmin(a.y(), std::fmin(b.y(), c.y())),
                  std::fmin(a.z(), std::fmin(b.z(), c.z())));
        point3 hi(std::fmax(a.x(), std::fmax(b.x(), c.x())),
                  std::fmax(a.y(), std::fmax(b.y(), c.y())),
                  std::fmax(a.z(), std::fmax(b.z(), c.z())));
        return aabb(lo, hi);
    }
};