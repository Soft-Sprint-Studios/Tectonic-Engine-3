/* SPDX-License-Identifier: 0BSD */
struct LightData 
{
    vec4 posRadius;
    vec4 colorVol;
    vec4 dirInner;
    vec4 shadowData;
    mat4 lightSpace;
    float shadowLayer; 
    float pad1;
    float pad2;
    float pad3;
};

layout(binding = 14) uniform sampler2DArrayShadow u_spotShadowMaps;
layout(binding = 15) uniform sampler2DArrayShadow u_pointShadowMaps;

layout(std430, binding = 10) readonly buffer LightBlock 
{
    LightData u_pointLights[32];
    LightData u_spotLights[32];
};

uniform int u_numPointLights;
uniform int u_numSpotLights;

layout(binding = 13) uniform sampler2DArrayShadow u_csmArray;

layout(std430, binding = 6) readonly buffer SunBlock 
{
    mat4 u_csmMatrices[4];
    vec4 u_csmSplitsLow;
    vec4 u_sunDirVol;
    vec4 u_sunColorEn;
    float u_csmSplit4;
    float u_sunVolSteps;
};

float SpotShadowCalc(vec3 worldPos, vec3 lightPos, float radius, mat4 lightSpaceMatrix, float layer) 
{
    if (layer < 0.0) 
        return 0.0;
	
    vec4 fragPosLightSpace = lightSpaceMatrix * vec4(worldPos, 1.0);
    vec3 projCoords = (fragPosLightSpace.xyz / fragPosLightSpace.w) * 0.5 + 0.5;
    if (projCoords.z > 1.0) 
        return 0.0;

    float visibility = texture(u_spotShadowMaps, vec4(projCoords.xy, layer, projCoords.z));
    return 1.0 - visibility;
}

float PointShadowCalc(vec3 worldPos, vec3 lightPos, float far_plane, float layer) 
{
    if (layer < 0.0) 
        return 0.0;

    vec3 d = worldPos - lightPos;
    vec3 ad = abs(d);
    float axisDist = max(ad.x, max(ad.y, ad.z));
    if (axisDist < 0.0001)
        return 0.0;

    int face;
    vec2 st;
    if (ad.x >= ad.y && ad.x >= ad.z)
    {
        face = d.x > 0.0 ? 0 : 1;
        st = vec2(d.x > 0.0 ? -d.z : d.z, -d.y) / ad.x;
    }
    else if (ad.y >= ad.z)
    {
        face = d.y > 0.0 ? 2 : 3;
        st = vec2(d.x, d.y > 0.0 ? d.z : -d.z) / ad.y;
    }
    else
    {
        face = d.z > 0.0 ? 4 : 5;
        st = vec2(d.z > 0.0 ? d.x : -d.x, -d.y) / ad.z;
    }

    float nearPlane = 0.1;
    float ndc = (far_plane + nearPlane) / (far_plane - nearPlane) - (2.0 * far_plane * nearPlane) / ((far_plane - nearPlane) * axisDist);
    float ref = ndc * 0.5 + 0.5;
    vec2 uv = st * 0.5 + 0.5;

    float visibility = texture(u_pointShadowMaps, vec4(uv, layer * 6.0 + float(face), ref));
    return 1.0 - visibility;
}

float CalculateSunShadow(vec3 worldPos, mat4 viewMat, sampler2DArrayShadow shadowArray)
{
    float viewDepth = abs((viewMat * vec4(worldPos, 1.0)).z);
    int layer = -1;

    if (viewDepth < u_csmSplitsLow.y)
    {
        layer = 0;
    }
    else if (viewDepth < u_csmSplitsLow.z)
    {
        layer = 1;
    }
    else if (viewDepth < u_csmSplitsLow.w)
    {
        layer = 2;
    }
    else if (viewDepth < u_csmSplit4)
    {
        layer = 3;
    }

    if (layer == -1) 
    {
        return 0.0;
    }

    vec4 fragPosLightSpace = u_csmMatrices[layer] * vec4(worldPos, 1.0);
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0) 
    {
        return 0.0;
    }

    float visibility = texture(shadowArray, vec4(projCoords.xy, layer, projCoords.z));
    return 1.0 - visibility;
}