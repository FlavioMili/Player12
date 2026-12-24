// Where the pixel's line of sight meets the ball; see ball.vert.
layout(location = 0) in vec3 at;
layout(location = 1) flat in vec4 ball;
layout(location = 2) flat in mat3 turned;

const float LEAST_COVER = 0.02;

// `normal` of the spot seen; returns how much of the pixel the ball covers.
// Just beside the ball the nearest spot of its outline is meant.
float meetBall(out vec3 normal)
{
  vec3 sight = normalize(at - frame.eye.xyz);
  vec3 toBall = ball.xyz - frame.eye.xyz;
  float along = dot(toBall, sight);
  vec3 aside = sight * along - toBall;
  float miss = length(aside);
  float pixel = max(length(vec2(dFdx(miss), dFdy(miss))), 1e-6);
  float inside = sqrt(max(ball.w * ball.w - miss * miss, 0.0));
  normal = normalize(aside - sight * inside);
  return clamp((ball.w - miss) / pixel + 0.5, 0.0, 1.0);
}

float depthOf(vec3 world)
{
  vec4 clip = frame.viewProjection * vec4(world, 1.0);
  return clip.z / clip.w;
}
