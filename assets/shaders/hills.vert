// (ai disclosure): inherited from chatgpt optimization run
uniform float time;
varying vec3 tint;

void main() {
    gl_Position = ftransform();
    gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;
    gl_FrontColor = gl_Color;
    tint = 0.65 + 0.35 * vec3(sin(time), sin(time + 2.1), sin(time + 4.2));
}
