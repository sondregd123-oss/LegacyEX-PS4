in vec2 aPosition;
float GridAxis(float value, vec4 edges, float scale)
{
    float middle = (edges.y + edges.z) * 0.5;
    float low = min((value - edges.x) / scale + edges.x, middle);
    float high = max((value - edges.w) / scale + edges.w, middle);
    float result = value >= edges.z ? high : value;
    return edges.y >= value ? low : result;
}
void main()
{
    vec2 position = vec2(GridAxis(aPosition.x, vr[34], vr[36].x), GridAxis(aPosition.y, vr[35], vr[36].y));
    vec4 world = MulRegs(vr[4], vr[5], vr[6], vr[7], vec4(position, 0.0, 1.0));
    vec4 view = MulRegs(vr[0], vr[1], vr[2], vr[3], world);
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    vColour = vec4(1.0);
    vTex = vec4(aPosition * vr[33].xy + vr[33].zw, 0.0, 0.0);
    vLight = vec4(0.0);
}
