void main()
{
    vec4 lit = vColour;
    if (vLight.z > 0.5)
        lit.xyz = lit.xyz * textureLod(uVertexTexture, vLight.xy, 0.0).xyz;
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    vec4 colour = texel * pr[4];
    colour.xyz = mix(colour.xyz, pr[2].xyz, pr[2].w);
    colour = colour * lit * pr[0];
    colour.xyz = mix(pr[1].xyz, colour.xyz, vTex.z);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
