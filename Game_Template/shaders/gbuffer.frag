/* SPDX-License-Identifier: 0BSD */
#include "common.h"
layout (location = 0) out vec2 gNormal;
layout (location = 1) out vec4 gAlbedo;
layout (location = 2) out vec2 gMRAO;
layout (location = 3) out vec2 gLightmapUV;

in vec2 TexCoord;
in vec2 v_LmCoord;
in float v_alpha;
in mat3 TBN;

layout(binding = 0) uniform sampler2D u_diffuse;
layout(binding = 1) uniform sampler2D u_normal;
layout(binding = 2) uniform sampler2D u_mraoMap;
layout(binding = 3) uniform sampler2D u_diffuse2;
layout(binding = 4) uniform sampler2D u_normal2;
layout(binding = 5) uniform sampler2D u_mraoMap2;

void main()
{
    float blend = v_alpha;

    vec4 alb1 = texture(u_diffuse, TexCoord);
    vec4 alb2 = texture(u_diffuse2, TexCoord);
    vec4 albedo = mix(alb1, alb2, blend);

    if (albedo.a < 0.1)
    {
        discard;
    }

    vec4 norm1 = texture(u_normal, TexCoord);
    vec4 norm2 = texture(u_normal2, TexCoord);
    vec3 n1 = norm1.rgb * 2.0 - 1.0;
    vec3 n2 = norm2.rgb * 2.0 - 1.0;
    vec3 tangentNormal = normalize(mix(n1, n2, blend));
    vec3 worldNormal = normalize(TBN * tangentNormal);

    vec4 mrao1 = texture(u_mraoMap, TexCoord);
    vec4 mrao2 = texture(u_mraoMap2, TexCoord);
    vec4 mrao = mix(mrao1, mrao2, blend);

    gNormal = EncodeNormal(worldNormal);
    gAlbedo = vec4(albedo.rgb, mrao.r);
    gMRAO = vec2(mrao.g, mrao.b);
    gLightmapUV = v_LmCoord;
}
