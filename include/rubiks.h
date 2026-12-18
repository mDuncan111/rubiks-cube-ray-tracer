#pragma once

#include "instance.h"
#include "material.h"
#include "quad.h"

// solved 3x3x3 cube centered at `center`. pitch is the distance between
// neighbouring cubie centers. If `moving` is given, every cubie in the layer
// at height moving_y (-1, 0 or 1) goes into that list instead of the main
// one, so that layer can be animated separately
inline shared_ptr<hittable_list> make_rubiks_cube(
    const point3& center, double pitch = 1.0,
    shared_ptr<hittable_list> moving = nullptr, int moving_y = 99)
{
    auto cube = make_shared<hittable_list>();

    // each cubie is a bit smaller than the pitch, which leaves the thin
    // gaps you see between real cubies
    const double half = pitch * 0.48;
    const double sticker_half = pitch * 0.4;
    const double lift = pitch * 0.002;   // keeps stickers from fighting the body surface

    // one cubie body, built once and shared by all 27 cubies
    auto plastic = make_shared<lambertian>(color(0.02, 0.02, 0.02));
    shared_ptr<hittable> body = make_box(point3(-half, -half, -half),
                                         point3(half, half, half), plastic);

    // one sticker per color, built once, lying flat and facing +z
    auto make_sticker = [&](const color& c) -> shared_ptr<hittable> {
        auto m = make_shared<lambertian>(c);
        return make_shared<quad>(point3(-sticker_half, -sticker_half, 0),
                                 vec3(2 * sticker_half, 0, 0),
                                 vec3(0, 2 * sticker_half, 0), m);
    };

    shared_ptr<hittable> red    = make_sticker(color(0.70, 0.05, 0.05));
    shared_ptr<hittable> orange = make_sticker(color(0.85, 0.25, 0.02));
    shared_ptr<hittable> white  = make_sticker(color(0.80, 0.80, 0.80));
    shared_ptr<hittable> yellow = make_sticker(color(0.85, 0.70, 0.00));
    shared_ptr<hittable> green = make_sticker(color(0.00, 0.50, 0.10));
    shared_ptr<hittable> blue   = make_sticker(color(0.00, 0.15, 0.70));

    // indexed by axis (0=x, 1=y, 2=z): standard scheme with white on top,
    // green in front, red on the right
    shared_ptr<hittable> positive_face[3] = { red, white, green };
    shared_ptr<hittable> negative_face[3] = { orange, yellow, blue };

    int placed = 0;

    // turn a sticker so it faces outward along `axis`, and put it on the cubie
    auto add_sticker = [&](hittable_list& dest, const point3& c, int axis, int sign,
                           shared_ptr<hittable> sticker) {
        vec3 n(0, 0, 0);
        n[axis] = sign;

        vec3 cx, cy, cz;
        rotation_taking_z_to(n, cx, cy, cz);

        dest.add(make_shared<instance>(sticker, cx, cy, cz, c + n * (half + lift)));
        placed++;
    };

    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            for (int z = -1; z <= 1; z++) {
                hittable_list& dest = (moving && y == moving_y) ? *moving : *cube;

                point3 c = center + pitch * vec3(x, y, z);
                dest.add(make_shared<instance>(body, c));
                placed++;

                // only cubies on the outside get stickers on that side
                int grid[3] = { x, y, z };
                for (int axis = 0; axis < 3; axis++) {
                    if (grid[axis] == 1)  add_sticker(dest, c, axis, +1, positive_face[axis]);
                    if (grid[axis] == -1) add_sticker(dest, c, axis, -1, negative_face[axis]);
                }
            }
        }
    }

    std::clog << "cube: " << placed << " instances of 1 body and 6 sticker shapes\n";
    return cube;
}