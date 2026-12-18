#pragma once

#include "hittable.h"
#include "vec3.h"
#include "rtutil.h"
#include "onb.h"

class sphere : public hittable {
public:
    sphere(const point3& center, double radius, shared_ptr<material> mat)
    : center(center), radius(std::fmax(0, radius)), mat(mat)
    {
        vec3 rvec(this->radius, this->radius, this->radius);
        bbox = aabb(center - rvec, center + rvec);
    }

    aabb bounding_box() const override { return bbox; }

        double pdf_value(const point3& origin, const vec3& direction) const override {
        hit_record rec;
        if (!this->hit(ray(origin, direction), 0.001, infinity, rec))
            return 0;

        double dist_squared = (center - origin).length_squared();
        if (dist_squared <= radius * radius)
            return 0;   // origin is inside the sphere, cone is undefined

        double cos_theta_max = std::sqrt(1 - radius * radius / dist_squared);
        double solid_angle = 2 * pi * (1 - cos_theta_max);
        return 1 / solid_angle;
    }

    vec3 random(const point3& origin) const override {
        vec3 direction = center - origin;
        double dist_squared = direction.length_squared();
        if (dist_squared <= radius * radius)
            return random_unit_vector();

        onb uvw(direction);
        return uvw.transform(random_to_sphere(radius, dist_squared));
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        vec3 oc = center - r.origin();
        double a = r.direction().length_squared();
        double h = dot(r.direction(), oc);
        double c = oc.length_squared() - radius * radius;

        double discriminant = h * h - a * c;
        if (discriminant < 0)
            return false;

        double sqrtd = std::sqrt(discriminant);

        double root = (h - sqrtd) / a;
        if (root <= t_min || root >= t_max) {
            root = (h + sqrtd) / a;
            if (root <= t_min || root >= t_max)
                return false;
        }

        rec.t = root;
        rec.p = r.at(rec.t);
        vec3 outward_normal = (rec.p - center) / radius;
        rec.set_face_normal(r, outward_normal);
        get_sphere_uv(outward_normal, rec.u, rec.v);
        rec.mat = mat;

        return true;
    }

private:
    point3 center;
    double radius;
    shared_ptr<material> mat;
    aabb bbox;

    // (u,v) via standard spherical coordinates; p is a point on a
    // UNIT sphere centered at the origin
    static void get_sphere_uv(const point3& p, double& u, double& v) {
        double theta = std::acos(-p.y());
        double phi = std::atan2(-p.z(), p.x()) + pi;

        u = phi / (2 * pi);
        v = theta / pi;
    }

        // direction inside the cone that the sphere covers, around +z
    static vec3 random_to_sphere(double radius, double dist_squared) {
        double r1 = random_double();
        double r2 = random_double();
        double z = 1 + r2 * (std::sqrt(1 - radius * radius / dist_squared) - 1);

        double phi = 2 * pi * r1;
        double x = std::cos(phi) * std::sqrt(1 - z * z);
        double y = std::sin(phi) * std::sqrt(1 - z * z);

        return vec3(x, y, z);
    }
};