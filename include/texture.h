#pragma once

#include "vec3.h"
#include "rtimage.h"
#include "perlin.h"

class texture {
public:
    virtual ~texture() = default;
    virtual color value(double u, double v, const point3& p) const = 0;
};

// wraps a flat color as a texture, so solid-color materials still work
class solid_color : public texture {
public:
    solid_color(const color& albedo) : albedo(albedo) {}
    solid_color(double r, double g, double b) : solid_color(color(r, g, b)) {}

    color value(double u, double v, const point3& p) const override {
        return albedo;
    }

private:
    color albedo;
};

class image_texture : public texture {
public:
    image_texture(const char* filename) : image(filename) {}

    color value(double u, double v, const point3& p) const override {
        if (image.height() <= 0)
            return color(0, 1, 1);   // fallback: cyan, obviously wrong, easy to spot

        // u,v in [0,1]; flip v since image coords go top-down, uv goes bottom-up
        u = clamp01(u);
        v = 1.0 - clamp01(v);

        int i = int(u * image.width());
        int j = int(v * image.height());
        const unsigned char* pixel = image.pixel_data(i, j);

        double color_scale = 1.0 / 255.0;
        return color(color_scale * pixel[0], color_scale * pixel[1], color_scale * pixel[2]);
    }

private:
    rtimage image;

    static double clamp01(double x) {
        if (x < 0.0) return 0.0;
        if (x > 1.0) return 1.0;
        return x;
    }
};

// marble: sine stripes along z, wobbled by turbulence
class noise_texture : public texture {
public:
    noise_texture(double scale, const color& tint = color(1, 1, 1))
        : scale(scale), tint(tint) {}

    color value(double u, double v, const point3& p) const override {
        double wobble = 10 * noise.turbulence(p, 7);
        return 0.5 * tint * (1 + std::sin(scale * p.z() + wobble));
    }

private:
    perlin noise;
    double scale;
    color tint;
};