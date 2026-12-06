#version 330
// Low-health curse shader: the wizard glows purple and crimson when close to defeat.
// Its conditional branch makes the effect respond to actual gameplay health.
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float curseLevel;
uniform float time;
out vec4 finalColor;

void main()
{
    vec4 pixel = texture(texture0, fragTexCoord) * fragColor * colDiffuse;
    if (pixel.a < 0.01)
    {
        finalColor = pixel;
        return;
    }
    if (curseLevel > 0.5)
    {
        float pulse = 0.28 + 0.15 * sin(time * 6.0);
        pixel.rgb = mix(pixel.rgb, vec3(0.93, 0.18, 0.52), pulse);
    }
    finalColor = pixel;
}
