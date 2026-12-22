// PcDrawBoxes: a shaded cube. On PC the corners come from constant arrays indexed by
// gl_VertexID; here from a vertex buffer: xyz = corner, w = face shade.
in vec4 aCorner;
out vec4 vTex;
uniform mat4 uMatrix;
void main()
{
    vTex = vec4(aCorner.w, 0.0, 0.0, 0.0);
    gl_Position = uMatrix * vec4(aCorner.x, aCorner.y, aCorner.z, 1.0);
}
