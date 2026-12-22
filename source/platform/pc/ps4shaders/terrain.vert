in vec4 aPosition;
in vec4 aTexture;
void main()
{
    vec3 position = aPosition.xyz * 0.0009765625;
    position.x = position.x + aTexture.w;
    position.y = position.y + vr[18].y;
    position.z = position.z + vr[18].z;
    vec4 view = MulRegs(vr[0], vr[1], vr[2], vr[3], vec4(position, 1.0));
    gl_Position = MulRegs(vr[8], vr[9], vr[10], vr[11], view);
    float packedColour = aPosition.w + 32768.0;
    vec3 colour = vec3(fract(packedColour * 3.0517578e-05), fract(packedColour * 0.0009765625), fract(packedColour * 0.03125));
    // Branch-free, and no compare against 0.0: LLVM turns abs(x) > 0.0 into an unordered
    // "x != 0" (V_CMP_NLG_F32), which shadPS4 cannot translate.
    float distance = length(view.xyz);
    float alphaDistance = abs(vr[17].w);
    float fade = clamp((alphaDistance - distance) / max(alphaDistance, 1e-6), 0.0, 1.0);
    fade = alphaDistance > 1e-6 ? fade : 0.0;
    float fadedAlpha = (1.0 - vr[40].x) * (1.0 - fade) + vr[40].x;
    float alpha = fract(packedColour * 1.5258789e-05) >= 0.5 ? fadedAlpha : 1.0;
    float light = aTexture.z;
    vLight = vec4(fract(light * 1.5258789e-05), fract(light * 0.00390625), 1.0, 0.0);
    vColour = vec4(colour, alpha);
    vTex = vec4(aTexture.xy * 0.00012207031, FogFactor(vr[17], view), 1.0);
}
