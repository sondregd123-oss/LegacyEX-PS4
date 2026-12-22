// PcDrawPanel: up to 4 cut-out rectangles, unrolled (no loops); uCutCount is a float here.
in vec4 vTex;
out vec4 oColour;
uniform sampler2D uImage;
uniform float uOpaque;
uniform vec4 uCuts[4];
uniform float uCutCount;
void main()
{
    float x = vTex.x;
    float y = vTex.y;
    float cut = 0.0;
    cut += step(0.5, uCutCount) * step(uCuts[0].x, x) * step(uCuts[0].y, y) * (1.0 - step(uCuts[0].z, x)) * (1.0 - step(uCuts[0].w, y));
    cut += step(1.5, uCutCount) * step(uCuts[1].x, x) * step(uCuts[1].y, y) * (1.0 - step(uCuts[1].z, x)) * (1.0 - step(uCuts[1].w, y));
    cut += step(2.5, uCutCount) * step(uCuts[2].x, x) * step(uCuts[2].y, y) * (1.0 - step(uCuts[2].z, x)) * (1.0 - step(uCuts[2].w, y));
    cut += step(3.5, uCutCount) * step(uCuts[3].x, x) * step(uCuts[3].y, y) * (1.0 - step(uCuts[3].z, x)) * (1.0 - step(uCuts[3].w, y));
    vec4 colour = texture(uImage, vec2(x, y));
    float alpha = uOpaque > 0.5 ? 1.0 : sqrt(colour.w);
    if (cut > 0.5 || alpha < 0.02)
        discard;
    oColour = vec4(colour.x, colour.y, colour.z, alpha);
}
