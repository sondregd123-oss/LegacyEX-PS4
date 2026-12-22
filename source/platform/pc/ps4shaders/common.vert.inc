uniform vec4 vr[41];
out vec4 vColour;
out vec4 vTex;
out vec4 vLight;
vec4 MulRegs(vec4 c0, vec4 c1, vec4 c2, vec4 c3, vec4 v)
{
    return c0 * v.x + c1 * v.y + c2 * v.z + c3 * v.w;
}
float FogFactor(vec4 fog, vec4 view)
{
    // No float == and no branches: a float equality compiles to V_CMP_NLG_F32, which shadPS4
    // cannot translate. The mode is rounded to an int and the result picked with ternaries.
    int mode = int(fog.z + 0.5);
    float farDistance = abs(fog.x);
    float nearDistance = abs(fog.y);
    float linearFog = clamp((farDistance - length(view.xyz)) / (farDistance - nearDistance), 0.0, 1.0);
    float expFog = clamp(exp2(view.z * 1.442695 * fog.x), 0.0, 1.0);
    float exp2Fog = clamp(exp2(view.z * 1.442695 * (view.z * -fog.x * fog.x)), 0.0, 1.0);
    float result = mode == 3 ? exp2Fog : 1.0;
    result = mode == 2 ? expFog : result;
    return mode == 1 ? linearFog : result;
}
vec4 LightmapCoordinates(vec2 light, vec4 uv2)
{
    vec2 coordinates = vec2(light.y, light.x) * 0.00390625;
    return vec4(fract(max(coordinates, uv2.xy)), 1.0, 0.0);
}
vec4 DirectionalLight(vec4 normal, vec4 dir0, vec4 dir1, vec4 col0, vec4 col1, vec4 ambient)
{
    normal = normal * inversesqrt(max(dot(normal, normal), 1e-20));
    vec4 light = ambient + max(dot(normal, dir0), 0.0) * col0 + max(dot(normal, dir1), 0.0) * col1;
    return clamp(light, 0.0, 1.0);
}
