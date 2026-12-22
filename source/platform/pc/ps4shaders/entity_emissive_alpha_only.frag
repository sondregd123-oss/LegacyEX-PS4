void main()
{
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    float glow = 0.0;
    if (texel.w > 0.0)
        glow = 1.0 - texel.w;
    vec3 rgb = texel.xyz * pr[4].xyz * pr[0].xyz;
    vec4 colour = vec4(mix(pr[1].xyz, rgb, vTex.z), glow * pr[4].w * pr[0].w);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
