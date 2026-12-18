#pragma once

#include "hittable.h"

#include <memory>
#include <vector>

using std::shared_ptr;
using std::make_shared;

class hittable_list : public hittable {
public:
    std::vector<shared_ptr<hittable>> objects;

    hittable_list() {}
    hittable_list(shared_ptr<hittable> object) { add(object); }

    void clear() {
        objects.clear();
        bbox = aabb();
    }

    void add(shared_ptr<hittable> object) {
        objects.push_back(object);
        bbox = aabb(bbox, object->bounding_box());
    }

    // copy another list's objects into this one (used to flatten meshes)
    void add_all(const hittable_list& other) {
        for (const auto& object : other.objects)
            add(object);
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        hit_record temp_rec;
        bool hit_anything = false;
        double closest_so_far = t_max;

        for (const auto& object : objects) {
            if (object->hit(r, t_min, closest_so_far, temp_rec)) {
                hit_anything = true;
                closest_so_far = temp_rec.t;
                rec = temp_rec;
            }
        }

        return hit_anything;
    }
    
    // a list of lights picks one at random and samples that one
    double pdf_value(const point3& origin, const vec3& direction) const override {
        if (objects.empty())
            return 0.0;

        double weight = 1.0 / objects.size();
        double sum = 0.0;
        for (const auto& object : objects)
            sum += weight * object->pdf_value(origin, direction);
        return sum;
    }

    vec3 random(const point3& origin) const override {
        if (objects.empty())
            return vec3(1, 0, 0);

        int pick = random_int(0, int(objects.size()) - 1);
        return objects[pick]->random(origin);
    }

    aabb bounding_box() const override { return bbox; }

private:
    aabb bbox;
};