#pragma once

#include "hittable_list.h"
#include "triangle.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

// one corner of a face line, like "12/5/9". indices are 1-based as in the
// file, and 0 means that part was missing
struct face_corner {
    int v = 0;
    int vt = 0;
    int vn = 0;
};

inline face_corner parse_corner(const std::string& token) {
    face_corner fc;
    std::vector<std::string> parts;
    std::stringstream ss(token);
    std::string piece;
    while (std::getline(ss, piece, '/'))
        parts.push_back(piece);

    if (parts.size() > 0 && !parts[0].empty()) fc.v  = std::stoi(parts[0]);
    if (parts.size() > 1 && !parts[1].empty()) fc.vt = std::stoi(parts[1]);
    if (parts.size() > 2 && !parts[2].empty()) fc.vn = std::stoi(parts[2]);
    return fc;
}

// obj indices start at 1, and negative ones count back from the end
inline int resolve_index(int idx, int count) {
    if (idx > 0) return idx - 1;
    if (idx < 0) return count + idx;
    return -1;
}

// loads an obj file into a list of triangles. offset and scale are applied
// to the vertices as they are read (uniform scale only, so normals stay valid)
inline shared_ptr<hittable_list> load_obj(
    const std::string& filename, shared_ptr<material> mat,
    const vec3& offset = vec3(0, 0, 0), double scale = 1.0, bool use_normals = true)
{
    auto mesh = make_shared<hittable_list>();

    std::ifstream in(filename);
    if (!in) {
        std::clog << "ERROR: could not open mesh file '" << filename << "'\n";
        return mesh;
    }

    std::vector<point3> positions;
    std::vector<tex_coord> uvs;
    std::vector<vec3> normals;

    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        std::string tag;
        iss >> tag;

        if (tag == "v") {
            double x, y, z;
            iss >> x >> y >> z;
            positions.push_back(point3(x, y, z) * scale + offset);
        } else if (tag == "vt") {
            double u, v;
            iss >> u >> v;
            uvs.push_back(tex_coord{u, v});
        } else if (tag == "vn") {
            double x, y, z;
            iss >> x >> y >> z;
            normals.push_back(unit_vector(vec3(x, y, z)));
        } else if (tag == "f") {
            std::vector<face_corner> corners;
            std::string token;
            while (iss >> token)
                corners.push_back(parse_corner(token));

            // faces can have more than 3 corners, so fan them out into triangles
            for (size_t i = 1; i + 1 < corners.size(); i++) {
                face_corner c[3] = { corners[0], corners[i], corners[i + 1] };

                int pidx[3], tidx[3], nidx[3];
                bool valid = true;
                bool has_uv = true;
                bool has_n = use_normals;

                for (int k = 0; k < 3; k++) {
                    pidx[k] = resolve_index(c[k].v, int(positions.size()));
                    tidx[k] = resolve_index(c[k].vt, int(uvs.size()));
                    nidx[k] = resolve_index(c[k].vn, int(normals.size()));

                    if (pidx[k] < 0 || pidx[k] >= int(positions.size())) valid = false;
                    if (tidx[k] < 0 || tidx[k] >= int(uvs.size())) has_uv = false;
                    if (nidx[k] < 0 || nidx[k] >= int(normals.size())) has_n = false;
                }
                if (!valid)
                    continue;

                tex_coord uv0{0, 0}, uv1{1, 0}, uv2{0, 1};
                if (has_uv) {
                    uv0 = uvs[tidx[0]];
                    uv1 = uvs[tidx[1]];
                    uv2 = uvs[tidx[2]];
                }

                const point3& p0 = positions[pidx[0]];
                const point3& p1 = positions[pidx[1]];
                const point3& p2 = positions[pidx[2]];

                if (has_n) {
                    mesh->add(make_shared<triangle>(p0, p1, p2, uv0, uv1, uv2,
                        normals[nidx[0]], normals[nidx[1]], normals[nidx[2]], mat));
                } else {
                    mesh->add(make_shared<triangle>(p0, p1, p2, uv0, uv1, uv2, mat));
                }
            }
        }
    }

    std::clog << "loaded " << filename << ": " << mesh->objects.size() << " triangles\n";
    return mesh;
}