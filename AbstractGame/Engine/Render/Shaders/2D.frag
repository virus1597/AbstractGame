#version 450
layout(set = 1, binding = 0) uniform sampler2D texSampler;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragPos;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) in vec2 Res;

layout(location = 0) out vec4 outColor;

void main() {
	 outColor = vec4(0.0);
     
    if (mod(gl_FragCoord.x, 10) <= 1 || mod(gl_FragCoord.y, 10) <= 1) {
        outColor = vec4(fragColor, 1);
    }

    
   // if (length(fragTexCoord - vec2(0.5, 0.5)) <= 0.5) {
        outColor = vec4(fragColor * texture(texSampler, fragTexCoord).rgb, 1);
    //}
}

