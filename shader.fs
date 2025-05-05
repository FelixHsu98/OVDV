#version 320 es
precision mediump float;
precision highp usampler2D;

in vec2 v_texCoord;
layout(location = 0) out vec4 outColor;

uniform usampler2D s_texture;
void main()
{
	int x = int(floor(v_texCoord.x));
	int y = int(floor(v_texCoord.y));
	bool isEven = (x % 2 == 0);
	vec3 yuv, rgb;
	ivec2 compressCoord = ivec2(x / 2, y);
	uvec4 textCol = texelFetch(s_texture, compressCoord, 0);

	uint U_raw = textCol.r & 0x03FFu;
	uint Y0_raw = textCol.g & 0x03FFu;
	uint V_raw = textCol.b & 0x03FFu;
	uint Y1_raw = textCol.a & 0x03FFu;
	
	if (isEven) {
		yuv.r = (float(textCol.g & 0x03FFu) / 1023.0);
		yuv.g = (float(textCol.r & 0x03FFu) / 1023.0) - 0.5;
		yuv.b = (float(textCol.b & 0x03FFu) / 1023.0) - 0.5;
	} else {
		yuv.r = (float(textCol.a & 0x03FFu) / 1023.0);
		yuv.g = (float(textCol.r & 0x03FFu) / 1023.0) - 0.5;
		yuv.b = (float(textCol.b & 0x03FFu) / 1023.0) - 0.5;
	}

	rgb = mat3(1.0,      1.0,       1.0,
		   0.0,     -0.34413,   1.772,
		   1.402,   -0.71414,   0.0     ) * yuv;

	outColor = clamp(vec4(rgb, 1.0), 0.0, 1.0);
	//outColor = vec4(float(textCol.r) / 1023.0, float(textCol.g) / 1023.0, float(textCol.b) / 1023.0, 1.0);
	//outColor = vec4(v_texCoord.y / 1080.0, 0.0, 0.0, 1.0);
	//outColor = vec4(float(compressCoord.x) / 960.0, 0.0, 0.0, 1.0);
}
