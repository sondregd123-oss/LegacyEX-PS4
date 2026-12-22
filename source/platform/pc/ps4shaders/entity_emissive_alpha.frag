void main()
{
    vec4 lit = vColour;
    if (vLight.z > 0.5)
        lit.xyz = lit.xyz * textureLod(uVertexTexture, vLight.xy, 0.0).xyz;
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    if (texel.w <= 0.0)
        discard;
    vec3 light = mix(lit.xyz, vec3(1.0), 1.0 - texel.w);
    vec3 rgb = mix(texel.xyz * pr[4].xyz, pr[2].xyz, pr[2].w);
    rgb = rgb * light * pr[0].xyz;
    vec4 colour = vec4(mix(pr[1].xyz, rgb, vTex.z), lit.w * pr[4].w * pr[0].w);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
