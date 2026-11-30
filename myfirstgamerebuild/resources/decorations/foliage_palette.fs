#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec3 leafLight;
uniform vec3 leafMid;
uniform vec3 leafDark;
out vec4 finalColor;
void main()
{
    vec4 sampleColor = texture(texture0,fragTexCoord);
    // 树冠位于原图上50行；底部树干/树根和最深的枝线保留原色。
    if (fragTexCoord.y < 50.0/64.0 && sampleColor.r > 0.24 && sampleColor.a > 0.01)
    {
        float shade = clamp((sampleColor.r-0.24)/0.45,0.0,1.0);
        sampleColor.rgb = shade < 0.55
            ? mix(leafDark,leafMid,shade/0.55)
            : mix(leafMid,leafLight,(shade-0.55)/0.45);
    }
    finalColor = sampleColor*fragColor;
}
