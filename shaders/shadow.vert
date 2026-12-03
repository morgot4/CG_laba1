#version 450

layout(std140, set = 0, binding = 0) uniform Scene {
    mat4 view_projection;
    mat4 shadow_view_projection;
} scene;

layout(std140, set = 1, binding = 0) uniform Object {
    mat4 model;
} object;

layout(location = 0) in vec3 in_position;

void main() {
    gl_Position = scene.shadow_view_projection * object.model * vec4(in_position, 1.0);
}
