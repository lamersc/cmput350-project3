// AI-ASSISTED (Claude): tints toward green as progress goes from 0 (start) to 1 (finish)
uniform sampler2D texture;
uniform float progress;
void main() {
    vec4 c = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    float grey = (c.r + c.g + c.b) / 3.0;            // keep each pixel's brightness
    vec3 green = vec3(0.25, 0.9, 0.35) * grey * 1.8;
    gl_FragColor = vec4(mix(c.rgb, green, progress), c.a);
}