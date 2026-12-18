#pragma once

#include "rtutil.h"
#include "vec3.h"

class perlin {
public:
    perlin() {
        for (int i = 0; i < point_count; i++)
            gradients[i] = random_unit_vector();

        make_permutation(perm_x);
        make_permutation(perm_y);
        make_permutation(perm_z);
    }

    // smooth value in roughly [-1, 1] at any point in space
    double noise(const point3& p) const {
        double u = p.x() - std::floor(p.x());
        double v = p.y() - std::floor(p.y());
        double w = p.z() - std::floor(p.z());

        int i = int(std::floor(p.x()));
        int j = int(std::floor(p.y()));
        int k = int(std::floor(p.z()));

        // gradients at the 8 corners of the lattice cell that contains p
        vec3 corners[2][2][2];
        for (int di = 0; di < 2; di++)
            for (int dj = 0; dj < 2; dj++)
                for (int dk = 0; dk < 2; dk++)
                    corners[di][dj][dk] = gradients[
                        perm_x[(i + di) & 255] ^
                        perm_y[(j + dj) & 255] ^
                        perm_z[(k + dk) & 255]];

        return interpolate(corners, u, v, w);
    }

    // several layers of noise, each twice as fine and half as strong
    double turbulence(const point3& p, int depth = 7) const {
        double sum = 0.0;
        point3 q = p;
        double weight = 1.0;

        for (int i = 0; i < depth; i++) {
            sum += weight * noise(q);
            weight *= 0.5;
            q = q * 2;
        }

        return std::fabs(sum);
    }

private:
    static constexpr int point_count = 256;
    vec3 gradients[point_count];
    int perm_x[point_count];
    int perm_y[point_count];
    int perm_z[point_count];

    static void make_permutation(int* perm) {
        for (int i = 0; i < point_count; i++)
            perm[i] = i;

        // shuffle
        for (int i = point_count - 1; i > 0; i--) {
            int target = random_int(0, i);
            int tmp = perm[i];
            perm[i] = perm[target];
            perm[target] = tmp;
        }
    }

    static double interpolate(const vec3 corners[2][2][2], double u, double v, double w) {
        // smoothstep the fractions so the grid doesn't show through
        double uu = u * u * (3 - 2 * u);
        double vv = v * v * (3 - 2 * v);
        double ww = w * w * (3 - 2 * w);

        double sum = 0.0;
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 2; j++) {
                for (int k = 0; k < 2; k++) {
                    vec3 offset(u - i, v - j, w - k);
                    sum += (i * uu + (1 - i) * (1 - uu))
                         * (j * vv + (1 - j) * (1 - vv))
                         * (k * ww + (1 - k) * (1 - ww))
                         * dot(corners[i][j][k], offset);
                }
            }
        }
        return sum;
    }
};