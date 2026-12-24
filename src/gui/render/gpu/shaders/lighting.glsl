// Lighting shared by every lit fragment shader. Sampler 0 is the shadow maps.
layout(set = 2, binding = 0) uniform sampler2DArrayShadow shadowMaps;

float shadowOf(int light, vec3 world, vec3 normal)
{
  vec4 clip = frame.lightViewProjection[light] * vec4(world + normal * 0.03, 1.0);
  vec3 at = clip.xyz / clip.w;
  vec2 uv = vec2(at.x * 0.5 + 0.5, 0.5 - at.y * 0.5);
  if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0))) || at.z > 1.0) return 1.0;
  float texel = 1.0 / float(textureSize(shadowMaps, 0).x);
  float sum = 0.0;
  for (int y = -1; y <= 1; ++y)
    for (int x = -1; x <= 1; ++x)
      sum += texture(shadowMaps, vec4(uv + vec2(x, y) * texel, float(light), at.z - 0.0002));
  return sum / 9.0;
}

// Linear light leaving the surface. roughness 0..1, specular = reflectance at
// normal incidence (0.04 for most things).
vec3 shade(vec3 albedo, vec3 normal, vec3 world, float roughness, float specular)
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
  int lights = int(frame.params.z);
  for (int light = 0; light < lights; ++light)
  {
    vec4 place = frame.lightPosition[light];
    vec3 toLight = place.w > 0.5 ? normalize(place.xyz - world) : place.xyz;
    float facing = dot(normal, toLight);
    if (facing <= 0.0) continue;
    vec3 halfway = normalize(toLight + toEye);
    float nh = max(dot(normal, halfway), 0.0);
    float nv = max(dot(normal, toEye), 0.05);
    float d = nh * nh * (a * a - 1.0) + 1.0;
    float distribution = a * a / (3.14159 * d * d);
    float k = a * 0.5;
    float visibility = 0.25 / ((facing * (1.0 - k) + k) * (nv * (1.0 - k) + k));
    float fresnel = specular + (1.0 - specular) * pow(1.0 - max(dot(halfway, toEye), 0.0), 5.0);
    vec3 light_ = frame.lightColor[light].rgb * facing * shadowOf(light, world, normal);
    lit += light_ * (albedo * (1.0 - fresnel) / 3.14159 * 2.2 + distribution * visibility * fresnel);
  }
  return lit;
}

vec3 applyFog(vec3 color, vec3 world)
{
  float distance_ = length(world - frame.eye.xyz);
  return mix(frame.fog.rgb, color, exp(-distance_ * frame.fog.w));
}

// What an opaque fragment writes: colour, and its depth for the lens effects.
vec4 opaqueOutput(vec3 color, vec3 world) { return vec4(applyFog(color, world), viewDepth(world)); }
