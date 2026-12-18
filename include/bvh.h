#pragma once

#include "hittable_list.h"

#include <algorithm>

class bvh_node : public hittable {
public:
    // takes a copy of the list, since building reorders the objects
    bvh_node(hittable_list list) : bvh_node(list.objects, 0, list.objects.size()) {}

    bvh_node(std::vector<shared_ptr<hittable>>& objects, size_t start, size_t end) {
        // box around everything in this range, then split along its longest side
        for (size_t i = start; i < end; i++)
            bbox = aabb(bbox, objects[i]->bounding_box());

        int axis = bbox.longest_axis();
        size_t span = end - start;

        if (span == 1) {
            left = right = objects[start];
        } else if (span == 2) {
            left = objects[start];
            right = objects[start + 1];
        } else {
            std::sort(objects.begin() + start, objects.begin() + end,
                [axis](const shared_ptr<hittable>& a, const shared_ptr<hittable>& b) {
                    return a->bounding_box().minimum[axis] < b->bounding_box().minimum[axis];
                });

            size_t mid = start + span / 2;
            left = make_shared<bvh_node>(objects, start, mid);
            right = make_shared<bvh_node>(objects, mid, end);
        }
    }

    bool hit(const ray& r, double t_min, double t_max, hit_record& rec) const override {
        if (!bbox.hit(r, t_min, t_max))
            return false;

        bool hit_left = left->hit(r, t_min, t_max, rec);
        // if the left side was hit, the right side only matters if it's closer
        bool hit_right = right->hit(r, t_min, hit_left ? rec.t : t_max, rec);

        return hit_left || hit_right;
    }

    aabb bounding_box() const override { return bbox; }

private:
    shared_ptr<hittable> left;
    shared_ptr<hittable> right;
    aabb bbox;
};