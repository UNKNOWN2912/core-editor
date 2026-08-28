#version 450

layout(location = 0) in vec3 aPos;

layout(set = 0, binding = 0) uniform UniformData
{
    mat4 projections[6];
    vec3 cameraPosition;
}
uniformData;

layout(location = 0) out OutputData
{
    vec3 fragPos;
    vec3 cameraPos;
    vec2 uv;
}
Output;

layout(push_constant) uniform PushConstant
{
    mat4 model;
    float intensity;
    uint projectionIndex;
}
pushConstant;

void main()
{
    Output.fragPos = vec3(uniformData.projections[pushConstant.projectionIndex] * pushConstant.model * vec4(aPos, 1.0));
    gl_Position = uniformData.projections[pushConstant.projectionIndex] * pushConstant.model * vec4(aPos, 1.0);
}