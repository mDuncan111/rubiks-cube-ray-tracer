#pragma once

#include "hittable.h"
#include "pdf.h"
#include "rtutil.h"
#include "texture.h"

// what a material hands back when a ray scatters
struct scatter_record {
    color attenuation;
    shared_ptr<pdf> pdf_ptr;
    bool skip_pdf = false;
    ray skip_pdf_ray;
};

class material {
public:
    virtual ~material() = default;

    virtual color emitted(const hit_record& rec) const {
        return color(0, 0, 0);
    }

    virtual bool scatter(const ray& r_in, const hit_record& rec, scatter_record& srec) const {
        return false;
    }

    // probability density of this material scattering r_in into `scattered`
    virtual double scattering_pdf(const ray& r_in, const hit_record& rec, const ray& scattered) const {
        return 0;
    }
};

// matte surface
class lambertian : public material {
public:
    lambertian(const color& albedo) : tex(make_shared<solid_color>(albedo)) {}
    lambertian(shared_ptr<texture> tex) : tex(tex) {}

    bool scatter(const ray& r_in, const hit_record& rec, scatter_record& srec) const override {
        srec.attenuation = tex->value(rec.u, rec.v, rec.p);
        srec.pdf_ptr = make_shared<cosine_pdf>(rec.normal);
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const ray& r_in, const hit_record& rec, const ray& scattered) const override {
        double cos_theta = dot(rec.normal, unit_vector(scattered.direction()));
        return (cos_theta < 0) ? 0 : cos_theta / pi;
    }

private:
    shared_ptr<texture> tex;
};

// mirror-like surface; fuzz > 0 roughens the reflection
class metal : public material {
public:
    metal(const color& albedo, double fuzz)
        : albedo(albedo), fuzz(fuzz < 1 ? fuzz : 1) {}

    bool scatter(const ray& r_in, const hit_record& rec, scatter_record& srec) const override {
        vec3 reflected = reflect(r_in.direction(), rec.normal);
        reflected = unit_vector(reflected) + (fuzz * random_unit_vector());

        srec.attenuation = albedo;
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        srec.skip_pdf_ray = ray(rec.p, reflected, r_in.time());

        // a fuzzed ray can dip below the surface, in which case absorb it
        return dot(reflected, rec.normal) > 0;
    }

private:
    color albedo;
    double fuzz;
};

// glass, water, etc.
class dielectric : public material {
public:
    dielectric(double refraction_index) : refraction_index(refraction_index) {}

    bool scatter(const ray& r_in, const hit_record& rec, scatter_record& srec) const override {
        double ri = rec.front_face ? (1.0 / refraction_index) : refraction_index;

        vec3 unit_direction = unit_vector(r_in.direction());
        double cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0);
        double sin_theta = std::sqrt(1.0 - cos_theta * cos_theta);

        // total internal reflection, or a probabilistic Fresnel reflection
        bool cannot_refract = ri * sin_theta > 1.0;
        vec3 direction;
        if (cannot_refract || reflectance(cos_theta, ri) > random_double())
            direction = reflect(unit_direction, rec.normal);
        else
            direction = refract(unit_direction, rec.normal, ri);

        srec.attenuation = color(1.0, 1.0, 1.0);
        srec.pdf_ptr = nullptr;
        srec.skip_pdf = true;
        srec.skip_pdf_ray = ray(rec.p, direction, r_in.time());
        return true;
    }

private:
    double refraction_index;

    // Schlick's approximation of Fresnel reflectance
    static double reflectance(double cosine, double refraction_index) {
        double r0 = (1 - refraction_index) / (1 + refraction_index);
        r0 = r0 * r0;
        return r0 + (1 - r0) * std::pow(1 - cosine, 5);
    }
};

// emits light instead of scattering it; used for lights
class diffuse_light : public material {
public:
    diffuse_light(const color& emit) : emit(emit) {}

    // only the front side glows, so a quad light doesn't shine out its back
    color emitted(const hit_record& rec) const override {
        if (!rec.front_face)
            return color(0, 0, 0);
        return emit;
    }

private:
    color emit;
};

// Scatters light equally in every direction, used for smoke and fog
class isotropic : public material {
public:
    isotropic(const color& albedo)
        : tex(make_shared<solid_color>(albedo)) {}

    isotropic(shared_ptr<texture> tex)
        : tex(tex) {}

    bool scatter(const ray& r_in, const hit_record& rec,
                 scatter_record& srec) const override {
        srec.attenuation = tex->value(rec.u, rec.v, rec.p);
        srec.pdf_ptr = make_shared<sphere_pdf>();
        srec.skip_pdf = false;
        return true;
    }

    double scattering_pdf(const ray& r_in, const hit_record& rec,
                          const ray& scattered) const override {
        return 1.0 / (4.0 * pi);
    }

private:
    shared_ptr<texture> tex;
};