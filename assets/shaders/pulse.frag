// AI-ASSISTED (Claude): brightness pulse over time
uniform sampler2D texture;
uniform float time;
void main() {
    vec4 c = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    float p = 0.5 + 0.5 * sin(time * 6.0);
    c.rgb += vec3(0.3) * p * c.a;
    gl_FragColor = c;
}