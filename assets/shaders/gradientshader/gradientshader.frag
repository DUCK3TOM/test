#version 450

struct ObjectData {
    mat4 transform;
    vec4 color;
    vec4 haloColor;
    float lineWidth;
    uint stipplePattern;
    float stippleFactor;
    uint hasHalo;
    uint hasRoundCaps;
    float totalLineLength;
    float padding1;
	float padding2;
};
layout(set = 0, binding = 0) readonly buffer ObjectBuffer {
    ObjectData objects[];
} objectBuffer;
layout(set = 0, binding = 1) uniform sampler2D texSampler;


layout(location = 1) in vec2 fragTexCoord;
layout(location = 3) in flat uint v_objectID;

layout(location = 0) out vec4 outColor;

void main() {
    // 定义渐变的两种颜色
    vec3 colorA = vec3(1.0, 1.0, 0.0); // 黄色 
    vec3 colorB = vec3(1.0, 0.0, 1.0); // 品红色 

    // 使用 Y 坐标计算一个从0到1的混合因子 t
    float t = (fragTexCoord.y + 1.0) / 2.0; 
    t = clamp(t, 0.0, 1.0); 

    // 线性插值计算渐变色
    vec3 gradientColor = mix(colorA, colorB, t); 

    // 从 SSBO 获取基色 
    vec4 baseColor = objectBuffer.objects[v_objectID].color;
    
    // 将计算出的渐变色与对象基色相乘，并使用基色的alpha
    outColor = vec4(gradientColor * baseColor.rgb, baseColor.a);
}