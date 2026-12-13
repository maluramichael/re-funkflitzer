#ifndef BOUNDS_H
#define BOUNDS_H

// the screen area and the radius of a model
#include "sim/dirty.h"

#include <limits.h>
#include <math.h>

// the larger distance from the origin along one axis
inline float Extent(float p_min, float p_max)
{
    float low = (float) fabs(p_min);
    float high = (float) fabs(p_max);

    return low > high ? low : high;
}

// half the size of a bounding box
struct Extents {
    float x;
    float y;
    float z;

    float Length() const { return (float) sqrt(y * y + z * z + x * x); }
};

// the screen area of a model
struct Bounds : public DirtyRect {
    // empty
    Bounds()
    {
        min.x = min.y = INT_MAX;
        max.x = max.y = -INT_MAX;
    }

    void Add(int p_x, int p_y)
    {
        if (p_x < min.x) {
            min.x = p_x;
        }

        if (p_y < min.y) {
            min.y = p_y;
        }

        if (p_x > max.x) {
            max.x = p_x;
        }

        if (p_y > max.y) {
            max.y = p_y;
        }
    }
};

#endif
