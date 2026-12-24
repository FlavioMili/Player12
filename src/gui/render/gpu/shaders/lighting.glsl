// Lighting shared by every lit fragment shader. Sampler 0 is the shadow maps.
layout(set = 2, binding = 0) uniform sampler2DArrayShadow shadowMaps;

// Single hardware 2x2 bilinear PCF tap (fast path for distant crowds).
float shadowOfFast(int light, vec3 world, vec3 normal)
{
  vec4 clip = frame.lightViewProjection[light] * vec4(world + normal * 0.04, 1.0);
  vec3 at = clip.xyz / clip.w;
  vec2 uv = vec2(at.x * 0.5 + 0.5, 0.5 - at.y * 0.5);
  if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))) || at.z > 1.0) return 1.0;
  return texture(shadowMaps, vec4(uv, float(light), at.z - 0.0005));
}

// 4-tap staggered hardware-bilinear PCF: each tap already evaluates a 2x2
// hardware comparison kernel, delivering smooth soft shadows with 55% fewer
// texture fetches than a 3x3 grid.
float shadowOf(int light, vec3 world, vec3 normal)
{
  vec4 clip = frame.lightViewProjection[light] * vec4(world + normal * 0.04, 1.0);
  vec3 at = clip.xyz / clip.w;
  vec2 uv = vec2(at.x * 0.5 + 0.5, 0.5 - at.y * 0.5);
  if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))) || at.z > 1.0) return 1.0;
  float texel = 1.0 / float(textureSize(shadowMaps, 0).x);
  float z = at.z - 0.00045;
  float sum = texture(shadowMaps, vec4(uv + vec2(-0.85, -0.35) * texel, float(light), z)) +
              texture(shadowMaps, vec4(uv + vec2( 0.35, -0.85) * texel, float(light), z)) +
              texture(shadowMaps, vec4(uv + vec2( 0.85,  0.35) * texel, float(light), z)) +
              texture(shadowMaps, vec4(uv + vec2(-0.35,  0.85) * texel, float(light), z));
  return sum * 0.25;
}

// Linear light leaving the surface, returning primary light shadow visibility
// so callers (e.g. grass grazing sheen) can reuse it without re-sampling.
vec3 shadeEx(vec3 albedo, vec3 normal, vec3 world, float roughness, float specular,
             bool receiveShadows, out float primaryVis)
{
  vec3 toEye = normalize(frame.eye.xyz - world);
  vec3 lit = albedo * mix(frame.groundAmbient.rgb, frame.skyAmbient.rgb, normal.z * 0.5 + 0.5);
  // Transient thunderstorm sky flash gives crisp cool rim fill without washing out night contrast.
  float flash = frame.weather.z;
  if (flash > 0.005)
  {
    lit += albedo * vec3(0.48, 0.62, 0.95) * (flash * (0.16 + 0.28 * max(normal.z, 0.0)));
  }
  float a = max(roughness * roughness, 0.002);
  float a2 = a * a;
  float k = a * 0.5;
  float nv = max(dot(normal, toEye), 0.05);
  float nvTerm = nv * (1.0 - k) + k;
  int lights = int(frame.params.z);
  primaryVis = 1.0;
  for (int light = 0; light < lights; ++light)
  {
    vec4 place = frame.lightPosition[light];
    vec3 toLight = place.w > 0.5 ? normalize(place.xyz - world) : place.xyz;
    float facing = dot(normal, toLight);
    if (facing <= 0.0) continue;
    float vis = (receiveShadows && frame.lightColor[light].w > 0.5)
                    ? shadowOf(light, world, normal)
                    : 1.0;
    if (light == 0) primaryVis = vis;
    vec3 halfway = normalize(toLight + toEye);
    float nh = max(dot(normal, halfway), 0.0);
    float d = nh * nh * (a2 - 1.0) + 1.0;
    float distribution = a2 / (3.14159 * d * d);
    float visibility = 0.25 / ((facing * (1.0 - k) + k) * nvTerm);
    float vh = 1.0 - max(dot(halfway, toEye), 0.0);
    float vh2 = vh * vh;
    float fresnel = specular + (1.0 - specular) * (vh2 * vh2 * vh);
    vec3 light_ = frame.lightColor[light].rgb * (facing * vis);
    lit += light_ * (albedo * ((1.0 - fresnel) * 0.70028) + distribution * visibility * fresnel);
  }
  return lit;
}

// Backwards-compatible wrapper for shaders that only need shaded radiance.
vec3 shade(vec3 albedo, vec3 normal, vec3 world, float roughness, float specular)
{
  float unusedVis;
  return shadeEx(albedo, normal, world, roughness, specular, true, unusedVis);
}

vec3 applyFog(vec3 color, vec3 world)
{
  float distance_ = length(world - frame.eye.xyz);
  return mix(frame.fog.rgb, color, exp(-distance_ * frame.fog.w));
}

// What an opaque fragment writes: colour, and its depth for the lens effects.
vec4 opaqueOutput(vec3 color, vec3 world) { return vec4(applyFog(color, world), viewDepth(world)); }
