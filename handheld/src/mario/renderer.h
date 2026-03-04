//
// Created by lumen on 3/24/2023.
//

#ifndef MARIO_RENDERER_H
#define MARIO_RENDERER_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "../client/renderer/gles.h"
#include "mariosupport.h"
#ifdef __cplusplus
extern "C" {
#endif

#include "libsm64.h"

#ifdef __cplusplus
}
#endif

typedef struct CollisionMesh
{
    size_t num_vertices;
    float *position;
    float *normal;
    float *color;
    uint16_t *index;

    GLuint vao;
    GLuint position_buffer;
    GLuint normal_buffer;
}
        CollisionMesh;

typedef struct MarioMesh
{
    size_t num_vertices;
    uint16_t *index;

    GLuint vao;
    GLuint position_buffer;
    GLuint normal_buffer;
    GLuint color_buffer;
    GLuint uv_buffer;
}
        MarioMesh;

typedef struct RenderState
{
    CollisionMesh collision;
    MarioMesh mario;
    GLuint world_shader;
    GLuint mario_shader;
    GLuint mario_texture;
} RenderState;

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

#endif //MINECRAFTCPP_RENDERER_H
