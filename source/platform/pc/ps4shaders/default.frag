uniform int uLayers;
uniform int uForceLod;
vec4 OverLayer(vec4 below, vec4 above)
{
    return vec4(mix(below.xyz, above.xyz, above.w), above.w + below.w * (1.0 - above.w));
}
void main()
{
    vec4 lit = vColour;
    if (vLight.z > 0.5)
        lit.xyz = lit.xyz * textureLod(uVertexTexture, vLight.xy, 0.0).xyz;
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    if (uForceLod != 0)
        texel = textureLod(uTexture0, vTex.xy, pr[8].x);
    vec4 colour = texel * pr[4];
    if (uLayers > 1)
        colour = OverLayer(colour, texture(uTexture1, vTex.xy) * pr[5]);
    if (uLayers > 2)
        colour = OverLayer(colour, texture(uTexture2, vTex.xy) * pr[6]);
    if (uLayers > 3)
        colour = OverLayer(colour, texture(uTexture3, vTex.xy) * pr[7]);
    colour.xyz = mix(colour.xyz, pr[2].xyz, pr[2].w);
    colour = colour * lit * pr[0];
    colour.xyz = mix(pr[1].xyz, colour.xyz, vTex.z);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
