in vec3 aPosition;
in vec4 aColour;
in vec4 aNormal;
in vec2 aTexture;
in vec2 aLight;
uniform vec4 br[215];
uniform int uLighting;
void main()
{
    int bone = int(aNormal.w * 127.0 + 0.5) * 4;
    vec4 boned = MulRegs(br[bone], br[bone + 1], br[bone + 2], br[bone + 3], vec4(aPosition, 1.0));
    vec4 view = MulRegs(vr[4], vr[5], vr[6], vr[7], boned);
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    vec4 colour = aColour.wzyx;
    vec4 light = vec4(1.0);
    if (uLighting != 0)
    {
        vec4 normal = MulRegs(br[bone], br[bone + 1], br[bone + 2], br[bone + 3], vec4(aNormal.xyz, 0.0));
        light = DirectionalLight(MulRegs(vr[4], vr[5], vr[6], vr[7], normal), vr[18], vr[19], vr[20], vr[21], vr[22]);
    }
    vColour = vec4(colour.xyz * light.xyz, colour.w * light.w);
    vLight = LightmapCoordinates(aLight, vr[16]);
    vec4 uv = MulRegs(vr[12], vr[13], vr[14], vr[15], vec4(aTexture, 0.0, 1.0));
    vTex = vec4(uv.xy, FogFactor(vr[17], view), 1.0);
}
