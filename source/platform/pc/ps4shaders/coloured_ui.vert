in vec2 aPosition;
in vec2 aTexture;
in vec4 aColour;
void main()
{
    vec4 world = MulRegs(vr[4], vr[5], vr[6], vr[7], vec4(aPosition, 0.0, 1.0));
    vec4 view = MulRegs(vr[0], vr[1], vr[2], vr[3], world);
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    vColour = aColour.wzyx;
    vTex = vec4(aTexture, 0.0, 0.0);
    vLight = vec4(0.0);
}
