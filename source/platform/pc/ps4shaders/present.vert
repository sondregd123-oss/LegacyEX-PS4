in vec2 aCorner;
out vec4 vTex;
void main()
{
    vTex = vec4(aCorner, 0.0, 0.0);
    gl_Position = vec4(aCorner * 2.0 - 1.0, 0.0, 1.0);
}
