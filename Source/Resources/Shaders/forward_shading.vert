#version 450

struct VertexOutput
{
    vec4 color;
    vec2 tex_coord;
};

struct MeshInstance
{
    vec3  position;
    uint  parent_id;
    vec4  rotation;
    float scale;
    uint  mesh_id;
    uint  texture_idx;
    float tiling_factor;
};

layout(std430, set = 1, binding = 0) readonly buffer MeshInstances
{
    MeshInstance instances[];
};
layout(std430, set = 2, binding = 0) readonly buffer VisibleMatrixIndices
{
    uint visible_matrix_indices[];
};
layout(std430, set = 2, binding = 1) readonly buffer OutputMatrices
{
    mat4 world_matrices[];
};
layout(std140, set = 0, binding = 0) uniform CameraUniform
{
    vec3 camera_pos;
    mat4 view_proj;
    vec4 frustum_planes[6];
}
ubo;

layout(location = 0) in vec3 i_pos;
layout(location = 1) in vec3 i_norm;
layout(location = 2) in vec4 i_tangent;
layout(location = 3) in vec2 i_tex_coord_0;
layout(location = 4) in vec4 i_color_0;

layout(location = 0) out VertexOutput o_vert_out;
layout(location = 2) out flat uint o_tex_idx;
layout(location = 3) out vec3 o_world_norm;
layout(location = 4) out float o_tex_repeat;
layout(location = 5) out vec3 o_frag_world_pos;
layout(location = 6) out vec3 o_cam_pos;

void main()
{
    uint         entity_idx   = visible_matrix_indices[gl_InstanceIndex];
    mat4         world_matrix = world_matrices[entity_idx];
    MeshInstance inst         = instances[entity_idx];

    gl_Position      = ubo.view_proj * world_matrix * vec4(i_pos, 1.0);
    o_frag_world_pos = vec3(world_matrix * vec4(i_pos, 1.0));
    o_cam_pos        = ubo.camera_pos;

    o_vert_out.color     = i_color_0;
    o_vert_out.tex_coord = i_tex_coord_0;
    o_world_norm         = mat3(world_matrix) * i_norm;
    o_tex_idx            = inst.texture_idx;
    o_tex_repeat         = inst.tiling_factor;
}
