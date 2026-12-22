// PcDrawPanel: a textured quad. On PC the corner comes from gl_VertexID; here from aCorner.
in vec2 aCorner;
out vec4 vTex;
uniform mat4 uMatrix;
uniform vec4 uSource;
void main()
{
    vTex = vec4(uSource.x + aCorner.x * uSource.z, uSource.y + aCorner.y * uSource.w, 0.0, 0.0);
    gl_Position = uMatrix * vec4(aCorner.x * 2.0 - 1.0, aCorner.y * 2.0 - 1.0, 0.0, 1.0);
}
