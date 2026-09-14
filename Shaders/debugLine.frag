#version 450

layout(location = 0) in InputData
{
    vec3 color;
    flat uint overlay;
}
Input;

layout(location = 0) out vec4 outcolor;

void main()
{
    outcolor = vec4(Input.color, 1);
    if (Input.overlay == 1)
    {
        gl_FragDepth = 0.1;
    }
    else
    {
        gl_FragDepth = gl_FragCoord.z;
    }
}