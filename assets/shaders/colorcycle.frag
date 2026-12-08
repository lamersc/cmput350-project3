// AI-ASSISTED (Claude): slow color cycle, intended for background layers
uniform sampler2D texture;
uniform float time;
void main() {
    vec4 c = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    if (c.rgb == vec3(0.0)) discard;
    vec3 k = 0.65 + 0.35 * vec3(sin(time), sin(time + 2.1), sin(time + 4.2));
    gl_FragColor = vec4(c.rgb * k, c.a);
}