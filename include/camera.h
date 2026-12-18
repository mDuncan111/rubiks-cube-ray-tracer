#pragma once

#include "hittable.h"
#include "rtutil.h"
#include "material.h"
#include "pdf.h"

#include <iostream>
#include <fstream>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

class camera {
public:
    double aspect_ratio = 16.0 / 9.0;
    int image_width = 400;
    int samples_per_pixel = 100;   // anti-aliasing sample count
    int max_depth = 50;   // max ray bounces before giving up
    color background = color(0, 0, 0);   // scene is lit only by emissive objects by default

    double vfov = 90;              // vertical field of view, degrees
    point3 lookfrom = point3(0, 0, 0);
    point3 lookat = point3(0, 0, -1);
    vec3 vup = vec3(0, 1, 0);      // "up" reference direction
    int num_threads = 0;           // 0 means use every core
    bool sample_lights = true;
    bool adaptive_sampling = false;
    int min_samples = 64;
    double noise_threshold = 0.05;
    double defocus_angle = 0;      // lens cone angle in degrees; 0 gives a sharp pinhole image
    double focus_dist = 10;        // distance from lookfrom to the plane that's in focus

    void render(const hittable& world, const hittable_list& lights) {
        initialize();

        std::vector<color> framebuffer(image_width * image_height);
        std::atomic<int> next_row(0);
        std::atomic<int> rows_done(0);
        std::atomic<long long> total_samples(0);

        // each worker grabs the next unclaimed row until none are left
        auto worker = [&]() {
            while (true) {
                int j = next_row.fetch_add(1);
                if (j >= image_height)
                    return;

                for (int i = 0; i < image_width; i++) {
                    color pixel_color(0, 0, 0);
                    double mean = 0;
                    double m2 = 0;
                    int used = 0;

                    for (int s = 0; s < samples_per_pixel; s++) {
                        ray r = get_ray(i, j);
                        color sample = ray_color(r, max_depth, world, lights);
                        pixel_color += sample;
                        used++;

                        if (!adaptive_sampling)
                            continue;

                        double brightness = 0.2126 * sample.x() + 0.7152 * sample.y() + 0.0722 * sample.z();
                        double delta = brightness - mean;
                        mean += delta / used;
                        m2 += delta * (brightness - mean);

                        // Check every 16 samples once we have enough information
                        if (used >= min_samples && used % 16 == 0) {
                            double variance = m2 / (used - 1);
                            double error = std::sqrt(variance / used);

                            if (error < noise_threshold * std::fmax(mean, 0.05))
                                break;
                        }
                    }

                    framebuffer[j * image_width + i] = pixel_color / used;
                    total_samples.fetch_add(used, std::memory_order_relaxed);
                }
                rows_done++;
            }
        };

        unsigned int count = (num_threads > 0) ? num_threads : std::thread::hardware_concurrency();
        if (count == 0)
            count = 4;

        std::vector<std::thread> pool;
        for (unsigned int t = 0; t < count; t++)
            pool.emplace_back(worker);

        while (rows_done < image_height) {
            std::clog << "\rRows done: " << rows_done << '/' << image_height << "   " << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        for (auto& t : pool)
            t.join();
        double average_samples = double(total_samples.load()) / (image_width * image_height);
        std::clog << "Average samples per pixel: " << average_samples << '\n';

        write_pfm(framebuffer);
        std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (const color& c : framebuffer)
            write_color(std::cout, c);

        std::clog << "\rDone, used " << count << " threads.          \n";
    }

private:
    int image_height;
    point3 center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;
    vec3 u, v, w;   // camera basis vectors: right, up, backward
    vec3 defocus_disk_u;           // lens disk radius vectors
    vec3 defocus_disk_v;

    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        center = lookfrom;

        double theta = degrees_to_radians(vfov);
        double h = std::tan(theta / 2);
        double viewport_height = 2 * h * focus_dist;
        double viewport_width = viewport_height * (double(image_width) / image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        vec3 viewport_u = viewport_width * u;
        vec3 viewport_v = viewport_height * -v;

        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        point3 viewport_upper_left = center - (focus_dist * w) - viewport_u / 2 - viewport_v / 2;
        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

        double defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int i, int j) const {
    // jitter within the pixel's square for anti-aliasing
        double px = -0.5 + random_double();
        double py = -0.5 + random_double();

        point3 pixel_sample = pixel00_loc
                         + ((i + px) * pixel_delta_u)
                         + ((j + py) * pixel_delta_v);

        point3 ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        vec3 ray_direction = pixel_sample - ray_origin;

    // shutter is open from time 0 to 1; each sample catches a different moment
        double ray_time = random_double();

        return ray(ray_origin, ray_direction, ray_time);
    }

    point3 defocus_disk_sample() const {
        vec3 p = random_in_unit_disk();
        return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    color ray_color(const ray& r, int depth, const hittable& world, const hittable_list& lights) const {
        if (depth <= 0)
            return color(0, 0, 0);

        hit_record rec;
        if (!world.hit(r, 0.001, infinity, rec))
            return background;

        color color_from_emission = rec.mat->emitted(rec);

        scatter_record srec;
        if (!rec.mat->scatter(r, rec, srec))
            return color_from_emission;

        // metal and glass: a single exact direction, nothing to weight
        if (srec.skip_pdf) {
            return color_from_emission
                + srec.attenuation * ray_color(srec.skip_pdf_ray, depth - 1, world, lights);
        }

        // mix light sampling with the material's own distribution
        shared_ptr<pdf> p = srec.pdf_ptr;
        if (sample_lights && !lights.objects.empty()) {
            auto to_lights = make_shared<hittable_pdf>(lights, rec.p);
            p = make_shared<mixture_pdf>(to_lights, srec.pdf_ptr);
        }

        ray scattered(rec.p, p->generate(), r.time());
        double pdf_val = p->value(scattered.direction());
        if (pdf_val <= 0)
            return color_from_emission;

        double scatter_pdf = rec.mat->scattering_pdf(r, rec, scattered);
        color incoming = ray_color(scattered, depth - 1, world, lights);
        color color_from_scatter = (srec.attenuation * scatter_pdf * incoming) / pdf_val;

        return color_from_emission + color_from_scatter;
    }

    static double linear_to_gamma(double c) {
        return c > 0 ? std::sqrt(c) : 0;
    }

    static void write_color(std::ostream& out, const color& pixel_color) {
        double r = linear_to_gamma(pixel_color.x());
        double g = linear_to_gamma(pixel_color.y());
        double b = linear_to_gamma(pixel_color.z());

        int ir = int(256 * std::fmin(std::fmax(r, 0.0), 0.999));
        int ig = int(256 * std::fmin(std::fmax(g, 0.0), 0.999));
        int ib = int(256 * std::fmin(std::fmax(b, 0.0), 0.999));

        out << ir << ' ' << ig << ' ' << ib << '\n';
    }

void write_pfm(const std::vector<color>& framebuffer) const {
    std::ofstream out("image.pfm", std::ios::binary);

    if (!out) {
        std::clog << "Could not create image.pfm\n";
        return;
    }

    // PFM stores the original linear color values as 32-bit floats.
    out << "PF\n";
    out << image_width << ' ' << image_height << '\n';
    out << "-1.0\n";

    // PFM stores image rows from bottom to top.
    for (int j = image_height - 1; j >= 0; j--) {
        for (int i = 0; i < image_width; i++) {
            const color& c = framebuffer[j * image_width + i];

            float rgb[3] = {
                static_cast<float>(c.x()),
                static_cast<float>(c.y()),
                static_cast<float>(c.z())
            };

            out.write(reinterpret_cast<const char*>(rgb), sizeof(rgb));
        }
    }

    if (!out)
        std::clog << "Error writing image.pfm\n";
}
};