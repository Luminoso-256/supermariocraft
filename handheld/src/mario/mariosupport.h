#ifndef MARIO_SUPPORT_H
#define MARIO_SUPPORT_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "renderer.h"

#define MARIO_MAX_SURFACES 128

//float MSP_lerp(float a, float b, float amount)
//{
//    return a + (b - a) * amount;
//}

#ifdef MARIO_SUPPORT_RENDERER_EXTENSIONS

static void load_collision_mesh( CollisionMesh *mesh,int surfaces_count,SM64Surface surfaces[])
{
    mesh->num_vertices = 3 * surfaces_count;
    mesh->position = static_cast<float *>(malloc(sizeof(float) * surfaces_count * 9));
    mesh->normal = static_cast<float *>(malloc(sizeof(float) * surfaces_count * 9));
    mesh->color = static_cast<float *>(malloc(sizeof(float) * surfaces_count * 9));
    worldUv = static_cast<float *>(malloc(sizeof(float) * surfaces_count * 6));
    mesh->index = static_cast<uint16_t *>(malloc(sizeof(uint16_t) * surfaces_count * 3));

    for( size_t i = 0; i < surfaces_count; ++i )
    {
        const struct SM64Surface *surf = &surfaces[i];

        float x1 = mesh->position[9*i+0] = surf->vertices[0][0];
        float y1 = mesh->position[9*i+1] = surf->vertices[0][1];
        float z1 = mesh->position[9*i+2] = surf->vertices[0][2];
        float x2 = mesh->position[9*i+3] = surf->vertices[1][0];
        float y2 = mesh->position[9*i+4] = surf->vertices[1][1];
        float z2 = mesh->position[9*i+5] = surf->vertices[1][2];
        float x3 = mesh->position[9*i+6] = surf->vertices[2][0];
        float y3 = mesh->position[9*i+7] = surf->vertices[2][1];
        float z3 = mesh->position[9*i+8] = surf->vertices[2][2];

        float nx = (y2 - y1) * (z3 - z2) - (z2 - z1) * (y3 - y2);
        float ny = (z2 - z1) * (x3 - x2) - (x2 - x1) * (z3 - z2);
        float nz = (x2 - x1) * (y3 - y2) - (y2 - y1) * (x3 - x2);
        float mag = sqrtf(nx * nx + ny * ny + nz * nz);
        nx /= mag;
        ny /= mag;
        nz /= mag;

        mesh->normal[9*i+0] = nx;
        mesh->normal[9*i+1] = ny;
        mesh->normal[9*i+2] = nz;
        mesh->normal[9*i+3] = nx;
        mesh->normal[9*i+4] = ny;
        mesh->normal[9*i+5] = nz;
        mesh->normal[9*i+6] = nx;
        mesh->normal[9*i+7] = ny;
        mesh->normal[9*i+8] = nz;

        for (int j=0; j<9; j++)
            mesh->color[9*i+j] = (0.5 + 0.25 * 1) * (.5+.5*mesh->normal[9*i+j]);

        mesh->index[3*i+0] = 3*i+0;
        mesh->index[3*i+1] = 3*i+1;
        mesh->index[3*i+2] = 3*i+2;
    }

    for( size_t i = 0; i < surfaces_count/2; i++ )
    {
        worldUv[12*i+0] = 0.f;
        worldUv[12*i+1] = 0.f;
        worldUv[12*i+2] = 4.f;
        worldUv[12*i+3] = 0.f;
        worldUv[12*i+4] = 0.f;
        worldUv[12*i+5] = 4.f;

        worldUv[12*i+6] = 0.f;
        worldUv[12*i+7] = 4.f;
        worldUv[12*i+8] = 4.f;
        worldUv[12*i+9] = 0.f;
        worldUv[12*i+10] = 0.f;
        worldUv[12*i+11] = 0.f;
    }
}

static void load_mario_mesh( MarioMesh *mesh, struct SM64MarioGeometryBuffers *marioGeo )
{
    mesh->index = static_cast<uint16_t *>(malloc(3 * SM64_GEO_MAX_TRIANGLES * sizeof(uint16_t)));
    for( int i = 0; i < 3 * SM64_GEO_MAX_TRIANGLES; ++i )
        mesh->index[i] = i;

    mesh->num_vertices = 3 * SM64_GEO_MAX_TRIANGLES;
}

static void update_mario_mesh( MarioMesh *mesh, struct SM64MarioGeometryBuffers *marioGeo )
{
    if( mesh->index == NULL )
        load_mario_mesh( mesh, marioGeo );

    mesh->num_vertices = 3 * marioGeo->numTrianglesUsed;

    glEnableClientState(GL_VERTEX_ARRAY);
  //  glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, marioGeo->position);
 //   glNormalPointer(GL_FLOAT, 0, marioGeo->normal);
    glColorPointer(3, GL_FLOAT, 0, marioGeo->color);
    glTexCoordPointer(2, GL_FLOAT, 0, marioGeo->uv);
}
#endif


#endif