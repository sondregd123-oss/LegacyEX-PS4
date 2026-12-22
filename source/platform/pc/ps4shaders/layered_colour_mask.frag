void main()
{
    vec4 lit = vColour;
    if (vLight.z > 0.5)
        lit.xyz = lit.xyz * textureLod(uVertexTexture, vLight.xy, 0.0).xyz;
    vec4 texelLod0 = textureLod(uTexture0, vTex.xy, 0.0);
    vec4 texelBiased = texture(uTexture0, vTex.xy);
    vec4 texel = vTex.x > 1.0 ? texelLod0 : texelBiased;
    vec4 colour = texel;
    vec2 atlasSize = pr[9].xy;
    vec2 pixel = floor(vTex.xy * atlasSize);
    vec3 tint = vec3(1.0);
    // Unrolled by hand: a loop indexes pr[] with a computed offset, which shadPS4 cannot handle
    // (FlattenExtendedUserdataPass), and the compiler takes no function-like macros.
    float cellCode0 = pr[10].w;
    vec2 cell0 = vec2(floor(cellCode0), floor(fract(cellCode0) * pr[9].y + 0.5));
    vec2 at0 = clamp(cell0 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[10].xyz, textureLod(uTexture1, (at0 + 0.5) / atlasSize, 0.0).x);
    float cellCode1 = pr[11].w;
    vec2 cell1 = vec2(floor(cellCode1), floor(fract(cellCode1) * pr[9].y + 0.5));
    vec2 at1 = clamp(cell1 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[11].xyz, textureLod(uTexture1, (at1 + 0.5) / atlasSize, 0.0).x);
    float cellCode2 = pr[12].w;
    vec2 cell2 = vec2(floor(cellCode2), floor(fract(cellCode2) * pr[9].y + 0.5));
    vec2 at2 = clamp(cell2 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[12].xyz, textureLod(uTexture1, (at2 + 0.5) / atlasSize, 0.0).x);
    float cellCode3 = pr[13].w;
    vec2 cell3 = vec2(floor(cellCode3), floor(fract(cellCode3) * pr[9].y + 0.5));
    vec2 at3 = clamp(cell3 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[13].xyz, textureLod(uTexture1, (at3 + 0.5) / atlasSize, 0.0).x);
    float cellCode4 = pr[14].w;
    vec2 cell4 = vec2(floor(cellCode4), floor(fract(cellCode4) * pr[9].y + 0.5));
    vec2 at4 = clamp(cell4 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[14].xyz, textureLod(uTexture1, (at4 + 0.5) / atlasSize, 0.0).x);
    float cellCode5 = pr[15].w;
    vec2 cell5 = vec2(floor(cellCode5), floor(fract(cellCode5) * pr[9].y + 0.5));
    vec2 at5 = clamp(cell5 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[15].xyz, textureLod(uTexture1, (at5 + 0.5) / atlasSize, 0.0).x);
    float cellCode6 = pr[16].w;
    vec2 cell6 = vec2(floor(cellCode6), floor(fract(cellCode6) * pr[9].y + 0.5));
    vec2 at6 = clamp(cell6 + pixel, vec2(0.0), atlasSize - 1.0);
    tint = mix(tint, pr[16].xyz, textureLod(uTexture1, (at6 + 0.5) / atlasSize, 0.0).x);
    colour.xyz = colour.xyz * tint;
    colour = colour * lit * pr[0];
    colour.xyz = mix(pr[1].xyz, colour.xyz, vTex.z);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
