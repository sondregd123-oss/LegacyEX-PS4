in vec4 vTex;
out vec4 oColour;
uniform vec4 uColour;
void main()
{
    oColour = vec4(uColour.x * vTex.x * uColour.w, uColour.y * vTex.x * uColour.w, uColour.z * vTex.x * uColour.w, uColour.w);
}
