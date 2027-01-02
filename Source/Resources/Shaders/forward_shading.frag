#version 450

#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_terminate_invocation : require

const vec3 scene_light_pos = vec3(1.0, 1000.0, 1.0);

struct VertexOutput
{
    vec4 color;
    vec2 tex_coord;
};

struct LightInstance
{
    vec3  color;
    float ambient_fact;
    float specular_fact;
};

layout(std430, set = 0, binding = 1) readonly buffer Lights
{
    LightInstance lights[];
};
layout(set = 3, binding = 0) uniform sampler2D u_textures[];

layout(push_constant) uniform SceneInfo
{
    uint sky_light_index;
}
scene_info;

layout(location = 0) in VertexOutput i_vert_out;
layout(location = 2) in flat uint i_tex_index;
layout(location = 3) in vec3 i_normal;
layout(location = 4) in float o_repeat;
layout(location = 5) in vec3 i_frag_pos;
layout(location = 6) in vec3 i_cam_pos;

layout(location = 0) out vec4 o_frag_out;

void main()
{
    vec4 color = i_vert_out.color * texture(u_textures[nonuniformEXT(i_tex_index)], i_vert_out.tex_coord * o_repeat);

    if (color.a == 0.0)
    {
        terminateInvocation;
    }

    vec3 ambient = lights[scene_info.sky_light_index].ambient_fact * lights[scene_info.sky_light_index].color;

    vec3 result = ambient;

    vec3  norm      = normalize(i_normal);
    vec3  light_dir = normalize(scene_light_pos - i_frag_pos);
    float diff      = max(dot(norm, light_dir), 0.0);
    vec3  diffuse   = diff * lights[scene_info.sky_light_index].color;

    result += diffuse;

    vec3  view_dir    = normalize(i_cam_pos - i_frag_pos);
    vec3  reflect_dir = reflect(-light_dir, norm);
    float spec        = pow(max(dot(view_dir, reflect_dir), 0.0), 32);
    vec3  specular    = lights[scene_info.sky_light_index].specular_fact * spec * lights[scene_info.sky_light_index].color;

    result += specular;

    o_frag_out = vec4(result, 1.0) * color;
}
