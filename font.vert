#version 320 es
layout(location = 0) in vec2 a_Position;
uniform mat4 u_projection;

void main()
{
	//gl_Position = vec4(a_Position, 0.0, 1.0);
	gl_Position = u_projection * vec4(a_Position, 0.0, 1.0);
}
