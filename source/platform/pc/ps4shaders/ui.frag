void main()
{
    // Sharp text (pr[30].x): the PC shader's sharp bilinear sampling, with fwidth and
    // textureSize from lmvlib.h, and ternaries instead of branches for shadPS4.
    float sharp = pr[30].x;
    vec2 size = textureSize(uTexture0, 0);
    vec2 t = vTex.xy * size;
    vec2 seam = floor(t + 0.5);
    vec2 px = max(fwidth(t), vec2(0.0001));
    vec2 sharpUv = (seam + clamp((t - seam) / px, -0.5, 0.5)) / size;
    vec2 uv = sharp > 0.5 ? sharpUv : vTex.xy;
    vec4 texel = texture(uTexture0, uv);
    vec3 unpremultiplied = min(texel.xyz / max(texel.w, 0.0001), vec3(1.0));
    texel.xyz = sharp > 0.5 ? unpremultiplied : texel.xyz;
    float alpha = vColour.w * texel.w * pr[0].w;
    vec3 rgb = vColour.xyz * texel.xyz * pr[4].xyz * pr[0].xyz;
    vec4 colour = vec4(rgb * alpha, alpha);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
