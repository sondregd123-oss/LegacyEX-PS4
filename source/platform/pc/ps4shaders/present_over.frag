in vec4 vTex;
out vec4 oColour;
uniform sampler2D uScreen;
uniform float uGamma;
void main()
{
    vec4 colour = texture(uScreen, vTex.xy);
    oColour = vec4(pow(max(colour.xyz, vec3(0.0)), vec3(uGamma)), sqrt(colour.w));
}
