/* SPDX-License-Identifier: 0BSD */
#include "common.h"

layout (location = 0) out vec2 gNormal;
layout (location = 1) out vec4 gAlbedo;
layout (location = 2) out vec2 gMRAO;

in vec2 TexCoord;
in mat3 TBN;

layout(binding = 0) uniform sampler2D u_diffuse;
layout(binding = 1) uniform sampler2D u_normal;
layout(binding = 2) uniform sampler2D u_mraoMap;

void main()
{
    vec4 albedo = texture(u_diffuse, TexCoord);

    if (albedo.a < 0.1)
    {
        discard;
    }

    vec4 normalSample = texture(u_normal, TexCoord);
    vec3 tsSample = normalSample.rgb * 2.0 - 1.0;
    vec3 tangentNormal = normalize(tsSample);

    if (!gl_FrontFacing)
    {
        tangentNormal = -tangentNormal;
    }

    vec3 worldNormal = normalize(TBN * tangentNormal);
    vec4 mrao = texture(u_mraoMap, TexCoord);

    gNormal = EncodeNormal(worldNormal);
    gAlbedo = vec4(albedo.rgb, mrao.r);
    gMRAO = vec2(mrao.g, mrao.b);
}
