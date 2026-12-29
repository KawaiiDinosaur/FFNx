/****************************************************************************/
//    This file is part of FFNx                                             //
//                                                                          //
//    FFNx is free software: you can redistribute it and/or modify          //
//    it under the terms of the GNU General Public License as published by  //
//    the Free Software Foundation, either version 3 of the License         //
//                                                                          //
//    FFNx is distributed in the hope that it will be useful,               //
//    but WITHOUT ANY WARRANTY; without even the implied warranty of        //
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         //
//    GNU General Public License for more details.                          //
/****************************************************************************/

#pragma once

#include <algorithm>

namespace ff7::field
{
struct eye_groups
{
    int left = -1;
    int right = -1;
};

// Finds the polygon groups of a head that show the eyes. Most models store them as left eye, right eye and mouth, but
// the mouth comes first in some of them. Mouth textures are the only ones mapped far below the first tile.
// Replacement models may also have textured skin. The eyes of the original models are much smaller than that (8 triangles
// at most, except for the single face group of Cait Sith), so larger groups are never taken for an eye.
// get_primitive returns the primitive of a textured group, or nullptr when the group has no texture.
template <typename GetPrimitive> eye_groups find_eye_groups(int num_groups, GetPrimitive get_primitive)
{
    constexpr float mouth_min_v = 1.5f;
    constexpr int max_eye_indices = 16 * 3;
    eye_groups eyes;

    for (int group = 0; group < num_groups; ++group)
    {
        const auto *primitive = get_primitive(group);
        if (!primitive || !primitive->vertices || !primitive->vertexcount)
            continue;

        if (static_cast<int>(primitive->indexcount) > max_eye_indices)
            continue;

        const auto *vertices = primitive->vertices;
        const bool is_mouth = std::all_of(vertices, vertices + primitive->vertexcount, [](const auto &vertex) { return vertex.v >= mouth_min_v; });
        if (is_mouth)
            continue;

        if (eyes.left < 0)
        {
            eyes.left = group;
        }
        else
        {
            eyes.right = group;
            break;
        }
    }

    return eyes;
}
} // namespace ff7::field
