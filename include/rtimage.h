#pragma once

#include "stb_image.h"

#include <cstdlib>
#include <iostream>

class rtimage {
public:
    rtimage() {}

    rtimage(const char* filename) {
        if (load(filename))
            return;
        std::clog << "ERROR: could not load image file '" << filename << "'.\n";
    }

    ~rtimage() {
        if (data)
            stbi_image_free(data);
    }

    bool load(const std::string& filename) {
        int n = bytes_per_pixel;
        data = stbi_load(filename.c_str(), &image_width, &image_height, &n, bytes_per_pixel);
        bytes_per_scanline = image_width * bytes_per_pixel;
        return data != nullptr;
    }

    int width() const { return (data == nullptr) ? 0 : image_width; }
    int height() const { return (data == nullptr) ? 0 : image_height; }

    const unsigned char* pixel_data(int x, int y) const {
        static unsigned char magenta[] = {255, 0, 255};   // fallback color for debugging
        if (data == nullptr)
            return magenta;

        x = clamp(x, 0, image_width);
        y = clamp(y, 0, image_height);

        return data + y * bytes_per_scanline + x * bytes_per_pixel;
    }

private:
    const int bytes_per_pixel = 3;
    unsigned char* data = nullptr;
    int image_width = 0;
    int image_height = 0;
    int bytes_per_scanline = 0;

    static int clamp(int x, int low, int high) {
        if (x < low) return low;
        if (x >= high) return high - 1;
        return x;
    }
};