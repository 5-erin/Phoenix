// Uber shader for world geometry

// TODO: Remove unnecessary variables
// - 21/06/2024

#version 460 core

uniform bool Phoenix_IsShadowMap;

in vec3 Frag_ModelPosition;
in vec3 Frag_WorldPosition;
in vec3 Frag_VertexNormal;
in vec4 Frag_Paint;
in vec2 Frag_TextureUV;
in mat4 Frag_Transform;
in vec4 Frag_RelativeToDirecLight;
//in mat3 Frag_TBN;
in vec3 Frag_CameraPosition;
in float Frag_Opacity;

out vec4 FragColor;

void main()
{
	if (Phoenix_IsShadowMap)
		discard;

	FragColor = vec4(Frag_Paint.xyz, Frag_Opacity);

	if (Frag_Opacity < 1.f)
	{
		FragColor = vec4(Frag_Paint.xyz, Frag_Opacity);
		gl_FragDepth = 0;
	}
}
