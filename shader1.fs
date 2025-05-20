#version 320 es
precision mediump float;
precision highp usampler2D;

in vec2 v_texCoord;
layout(location = 0) out vec4 outColor;

uniform usampler2D s_texture;
void main()
{
	uvec4 UY, VY;
	int x = int(floor(v_texCoord.x));
	int y = int(floor(v_texCoord.y));
	bool isEven = (x % 2 == 0);
	vec3 yuv, rgb;

	if (isEven) {
		UY = texelFetch(s_texture, ivec2(x, y), 0);
		VY = texelFetch(s_texture, ivec2(x + 1, y), 0);
	} else {
		UY = texelFetch(s_texture, ivec2(x - 1, y), 0);
		VY = texelFetch(s_texture, ivec2(x, y), 0);
	}

	uint U_raw = ((UY.g << 8) | UY.b) & 0x03FFu;
	uint Y0_raw = ((UY.a << 8) | UY.r) & 0x03FFu;
	uint V_raw = ((VY.g << 8) | VY.b) & 0x03FFu;
	uint Y1_raw = ((VY.a << 8) | VY.r) & 0x03FFu;
	
	if (isEven)
		yuv.r = (float(Y0_raw) / 1023.0);
	else
		yuv.r = (float(Y1_raw) / 1023.0);


	yuv.g = (float(U_raw) / 1023.0) - 0.5;
	yuv.b = (float(V_raw) / 1023.0) - 0.5;

	rgb = mat3(1.0,      1.0,       1.0,
		   0.0,     -0.34413,   1.772,
		   1.402,   -0.71414,   0.0     ) * yuv;

	outColor = clamp(vec4(rgb, 1.0), 0.0, 1.0);
}
