in vec4 vTex;
out vec4 oColour;
uniform sampler2D uImage;
void main()
{
    oColour = texture(uImage, vec2(vTex.x, 1.0 - vTex.y));
}
