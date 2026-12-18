#pragma once

#include "hittable.h"
#include "hittable_list.h"

// a parallelogram: corner Q plus two edge vectors u and v
class quad : public hittable {
public:
    quad(const point3& Q, const vec3& u, const vec3& v, shared_ptr<material> mat)
        : Q(Q), u(u), v(v), mat(mat)
    {
        vec3 n = cross(u, v);
        normal = unit_vector(n);
        D = dot(normal, Q);
        w = n / dot(n, n);
        area = n.length();

        // box around all four corners
        bbox = aabb(aabb(Q, Q + u + v), aabb(Q + u, Q + v));
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        double denom = dot(normal, r.direction());

        // ray runs parallel to the plane
        if (std::fabs(denom) < 1e-8)
            return false;

        double t = (D - dot(normal, r.origin())) / denom;
        if (t <= t_min || t >= t_max)
            return false;

        // where in the plane did we land, in terms of the u and v edges
        point3 p = r.at(t);
        vec3 planar = p - Q;
        double alpha = dot(w, cross(planar, v));
        double beta = dot(w, cross(u, planar));

        if (alpha < 0 || alpha > 1 || beta < 0 || beta > 1)
            return false;

        rec.t = t;
        rec.p = p;
        rec.u = alpha;
        rec.v = beta;
        rec.mat = mat;
        rec.set_face_normal(r, normal);
        return true;
    }

    aabb bounding_box() const override { return bbox; }
        double pdf_value(const point3& origin, const vec3& direction) const override {
        hit_record rec;
        if (!this->hit(ray(origin, direction), 0.001, infinity, rec))
            return 0;

        double dist_squared = rec.t * rec.t * direction.length_squared();
        double cosine = std::fabs(dot(direction, rec.normal) / direction.length());
        return dist_squared / (cosine * area);
    }

    vec3 random(const point3& origin) const override {
        point3 p = Q + (random_double() * u) + (random_double() * v);
        return p - origin;
    }

private:
    point3 Q;
    vec3 u, v;
    vec3 w;          // cached so alpha/beta need no division per hit
    vec3 normal;
    double D;        // plane equation: dot(normal, X) = D
    shared_ptr<material> mat;
    aabb bbox;
    double area;
};

// axis-aligned box from two opposite corners, built out of six quads
inline shared_ptr<hittable_list> make_box(const point3& a, const point3& b, shared_ptr<material> mat) {
    auto sides = make_shared<hittable_list>();

    point3 lo(std::fmin(a.x(), b.x()), std::fmin(a.y(), b.y()), std::fmin(a.z(), b.z()));
    point3 hi(std::fmax(a.x(), b.x()), std::fmax(a.y(), b.y()), std::fmax(a.z(), b.z()));

    vec3 dx(hi.x() - lo.x(), 0, 0);
    vec3 dy(0, hi.y() - lo.y(), 0);
    vec3 dz(0, 0, hi.z() - lo.z());

    sides->add(make_shared<quad>(point3(lo.x(), lo.y(), hi.z()),  dx,  dy, mat));  // front
    sides->add(make_shared<quad>(point3(hi.x(), lo.y(), hi.z()), -dz,  dy, mat));  // right
    sides->add(make_shared<quad>(point3(hi.x(), lo.y(), lo.z()), -dx,  dy, mat));  // back
    sides->add(make_shared<quad>(point3(lo.x(), lo.y(), lo.z()),  dz,  dy, mat));  // left
    sides->add(make_shared<quad>(point3(lo.x(), hi.y(), hi.z()),  dx, -dz, mat));  // top
    sides->add(make_shared<quad>(point3(lo.x(), lo.y(), lo.z()),  dx,  dz, mat));  // bottom

    return sides;
}