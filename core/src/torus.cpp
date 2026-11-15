#include <cmath>

#include "math_helper.h"
#include "torus.h"

struct vec {
    float x;
    float y;
    float z;
};

void genTorusPoint(float* vertex, float outerRadius, float innerRadius,
                   float tubeSides, float ringSides, int tube, int ring) {
    float angle = float(tube) / tubeSides * 2 * PI;
    float xL = innerRadius * cos(angle);
    float yL = innerRadius * sin(angle);

    float outerAngle = float(ring) / ringSides * 2 * PI;
    float x = (outerRadius + xL) * cos(outerAngle);
    float y = (outerRadius + xL) * sin(outerAngle);
    float z = yL;

    vertex[0] = x;
    vertex[1] = y;
    vertex[2] = z;
    // TODO: Add normals and tex coords
}

// made by yours truly
void genTorus(float outerRadius, float innerRadius, int tubeSides,
              int ringSides, float*& outVertices, size_t& outNumVerts) {
    float* vertices = new float[(tubeSides * ringSides * 6) * 8];

    int vi = 0;
    for (int i = 0; i < tubeSides; i++) {
        for (int j = 0; j < ringSides; j++) {

            int in = (i + 1) % tubeSides;
            int jn = (j + 1) % tubeSides;

            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, i, j);
            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, in, j);
            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, in, jn);

            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, in, jn);
            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, i, jn);
            genTorusPoint(&vertices[8 * vi++], outerRadius, innerRadius,
                          tubeSides, ringSides, i, j);
        }
    }

    outVertices = vertices;
    outNumVerts = (tubeSides * ringSides * 6);
}