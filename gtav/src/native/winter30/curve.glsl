// The final color is display encoded. White maps to 0.733 (roughly
// half the light in sRGB). A common RGB gain avoids changing hue.
// Below 20% the night scene is unchanged. No additional texture read.
void main(){
    baseFilter();
    vec3 rgb=clamp(OUT_PIXEL.rgb,0.0,1.0);
    float peak=max(max(rgb.r,rgb.g),rgb.b);
    OUT_PIXEL.rgb=rgb*(1.0-max(peak-0.20,0.0)/3.0);
}
