void main()
{
    vec4 lit = vColour;
    if (vLight.z > 0.5)
        lit.xyz = lit.xyz * textureLod(uVertexTexture, vLight.xy, 0.0).xyz;
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    if (texel.x + texel.y + texel.z + texel.w <= 0.0) // texels are never negative; avoids a float ==
        discard;
    vec4 tint = (lit - 1.0) * texel.w + 1.0;
    vec3 rgb = texel.xyz * pr[4].xyz * pr[0].xyz * tint.xyz;
    vec4 colour = vec4(mix(pr[1].xyz, rgb, vTex.z), texel.w * tint.w * pr[0].w);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
