in vec4 vTex;
out vec4 oColour;
uniform sampler2D uScreen;
uniform float uGamma;
void main()
{
    vec3 colour = texture(uScreen, vTex.xy).xyz;
    oColour = vec4(pow(max(colour, vec3(0.0)), vec3(uGamma)), 1.0);
}
