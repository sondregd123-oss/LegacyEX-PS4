void main()
{
    vec4 colour = texture(uTexture0, vTex.xy);
    colour.xyz = colour.xyz * pr[4].xyz;
    colour = colour * pr[0] + pr[3];
    colour = vec4(colour.xyz * colour.w, colour.w);
    if (colour.w < uAlphaReference)
        discard;
    oColour = colour;
}
