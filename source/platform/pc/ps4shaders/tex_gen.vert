in vec3 aPosition;
in vec4 aColour;
in vec4 aNormal;
in vec2 aTexture;
in vec2 aLight;
void main()
{
    vec4 object = MulRegs(vr[4], vr[5], vr[6], vr[7], vec4(aPosition, 1.0));
    vec4 view = MulRegs(vr[0], vr[1], vr[2], vr[3], object);
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    vColour = aColour.wzyx;
    vLight = LightmapCoordinates(aLight, vr[16]);
    vec4 generated = MulRegs(vr[23], vr[24], vr[25], vr[26], view) + MulRegs(vr[27], vr[28], vr[29], vr[30], object);
    vec4 uv = MulRegs(vr[12], vr[13], vr[14], vr[15], generated);
    vTex = vec4(uv.xy, FogFactor(vr[17], view), 1.0);
}
