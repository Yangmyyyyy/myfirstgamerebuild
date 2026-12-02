#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 finalColor;
void main()
{
    vec4 pixel = texture(texture0, fragTexCoord);
    // 原作者方框的内部纯蓝色；只在绘制此UI时透明，不改动原PNG。
    vec3 background = vec3(67.0,147.0,214.0)/255.0;
    if (distance(pixel.rgb, background) < 0.002) discard;
    finalColor = pixel * colDiffuse * fragColor;
}
