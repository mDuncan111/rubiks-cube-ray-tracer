#include "vec3.h"
#include "ray.h"
#include "hittable_list.h"
#include "sphere.h"
#include "triangle.h"
#include "camera.h"
#include "material.h"
#include "texture.h"
#include "mesh.h"
#include "bvh.h"
#include "rubiks.h"
#include "rotate.h"
#include "constant_medium.h"

int main() {
    hittable_list world;
    hittable_list lights;

    auto ground_marble = make_shared<noise_texture>(4.0, color(0.85, 0.85, 0.8));
    auto ground = make_shared<lambertian>(ground_marble);
    auto light_mat = make_shared<diffuse_light>(color(7, 7, 7));

    world.add(make_shared<sphere>(point3(0, -1001.5, 0), 1000, ground));

    auto light = make_shared<sphere>(point3(3, 6, 4), 1.5, light_mat);
    world.add(light);
    lights.add(light);

    
    // A small cloud of smoke beside the Rubik's Cube
    auto smoke_boundary = make_shared<sphere>(
        point3(-2.6, -0.2, 1.0), 1.4,
        make_shared<lambertian>(color(1, 1, 1))
    );

    world.add(make_shared<constant_medium>(
        smoke_boundary, 0.3, color(0.9, 0.9, 0.95)
    ));


    // Keep the top layer separate so it can rotate
    auto top_layer = make_shared<hittable_list>();
    world.add_all(*make_rubiks_cube(point3(0, 0, 0), 1.0, top_layer, 1));

    // Rotate the top layer while the shutter is open
    auto top_tree = make_shared<bvh_node>(*top_layer);
    world.add(make_shared<rotate_over_time>(top_tree, 1, point3(0, 0, 0), 10, 22));

    camera cam;
    cam.aspect_ratio = 16.0 / 9.0;
    cam.image_width = 400;
    cam.samples_per_pixel = 300;
    cam.adaptive_sampling = true;
    cam.max_depth = 50;
    cam.background = color(0, 0, 0);
    cam.vfov = 30;
    cam.lookfrom = point3(4.5, 3.5, 5.5);
    cam.lookat = point3(0, 0, 0);
    cam.vup = vec3(0, 1, 0);
    cam.sample_lights = true;
    // Use all available threads
    cam.num_threads = 0;
    
    cam.defocus_angle = 1.0;
    cam.focus_dist = (cam.lookfrom - point3(1.5, 1.5, 1.5)).length();

    bvh_node tree(world);
    cam.render(tree, lights);
}