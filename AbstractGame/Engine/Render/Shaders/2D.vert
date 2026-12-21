#version 450

layout(push_constant) uniform PushConstants {
    mat4 model;
} push;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
    vec2 resolution;
} ubo;

layout(set = 1, binding = 0) uniform sampler2D texSampler;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColor;
layout(location = 2) in vec2 inTexCoord;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec3 fragPos;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) out vec2 Res;

void main() {
    // 1. Центр объекта в мире (4-й столбец матрицы model)
    vec3 centerWorldPos = push.model[3].xyz;

    // 2. Извлекаем масштаб по осям X и Y (длина столбцов матрицы model)
    vec2 scale = vec2(length(push.model[0].xyz), length(push.model[1].xyz));

    // 3. Векторы "вправо" и "вверх" камеры в мировом пространстве
    vec3 camRight = vec3(ubo.view[0][0], ubo.view[1][0], ubo.view[2][0]);
    vec3 camUp    = vec3(ubo.view[0][1], ubo.view[1][1], ubo.view[2][1]);

    // 4. Мировая позиция текущей вершины билборда
    vec3 worldPos = centerWorldPos
                  + camRight * (inPosition.x * scale.x)
                  + camUp    * (inPosition.y * scale.y);

    gl_Position  = ubo.proj * ubo.view * vec4(worldPos, 1.0);
    fragColor    = inColor;
    fragPos      = inPosition;
    fragTexCoord = inTexCoord;
    Res          = ubo.resolution;
}
