// (ai disclosure): inherited from chatgpt optimization run
uniform sampler2D texture;
varying vec3 tint;

void main() {
    vec4 c = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    if (c.rgb == vec3(0.0)) discard;
    gl_FragColor = vec4(c.rgb * tint, c.a);
}
