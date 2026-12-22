in vec3 aPosition;
in vec4 aColour;
in vec4 aNormal;
in vec2 aTexture;
in vec2 aLight;
void main()
{
    vec4 world = MulRegs(vr[4], vr[5], vr[6], vr[7], vec4(aPosition, 1.0));
    vec4 view = MulRegs(vr[0], vr[1], vr[2], vr[3], world);
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    vec4 normal = MulRegs(vr[0], vr[1], vr[2], vr[3], MulRegs(vr[4], vr[5], vr[6], vr[7], aNormal));
    vec4 light = DirectionalLight(normal, vr[18], vr[19], vr[20], vr[21], vr[22]);
    vec4 colour = aColour.wzyx;
    vColour = vec4(colour.xyz * light.xyz, colour.w * light.w);
    vLight = LightmapCoordinates(aLight, vr[16]);
    vec4 uv = MulRegs(vr[12], vr[13], vr[14], vr[15], vec4(aTexture, 0.0, 1.0));
    vTex = vec4(uv.xy, FogFactor(vr[17], view), 1.0);
}
