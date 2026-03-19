varying vec2 vST;

uniform sampler2D uLiquidTex;
uniform sampler2D uEffectTex;
uniform sampler2D uMaskTex;
uniform int uViewMode;
uniform int uContourOn;
uniform int uMaskOverlayOn;

void
main()
{
	vec4 liquid = texture2D(uLiquidTex, vST);
	float effect = texture2D(uEffectTex, vST).r;
	float mask = texture2D(uMaskTex, vST).r;
	vec3 water_color = vec3(0.20, 0.45, 0.95);
	vec3 oil_color = vec3(0.85, 0.58, 0.12);
	vec3 acid_color = vec3(0.28, 0.95, 0.28);
	vec3 mana_color = vec3(0.95, 0.30, 0.95);

	vec3 base_color = liquid.r * water_color + liquid.g * oil_color + liquid.b * acid_color + liquid.a * mana_color;
	float wm_glow = min(liquid.r, liquid.a);
	base_color += vec3(0.18, 0.30, 0.42) * wm_glow;
	base_color += vec3(effect * 0.35, effect * 0.14, 0.0);
	if(uViewMode == 1)
	{
		float max_liquid = max(max(liquid.r, liquid.g), max(liquid.b, liquid.a));
		if(max_liquid < 0.01)
		{
			base_color = vec3(0.05, 0.06, 0.07);
		}
		else if(liquid.r >= liquid.g && liquid.r >= liquid.b && liquid.r >= liquid.a)
		{
			base_color = water_color;
		}
		else if(liquid.g >= liquid.r && liquid.g >= liquid.b && liquid.g >= liquid.a)
		{
			base_color = oil_color;
		}
		else if(liquid.b >= liquid.r && liquid.b >= liquid.g && liquid.b >= liquid.a)
		{
			base_color = acid_color;
		}
		else
		{
			base_color = mana_color;
		}
	}
	if(uViewMode == 2)
	{
		base_color = vec3(effect, effect * 0.3, 1.0 - effect);
	}
	if(mask > 0.5)
	{
		base_color = vec3(0.10, 0.11, 0.12);
	}
	else if(uMaskOverlayOn == 1)
	{
		base_color *= 1.08;
	}
	if(uContourOn == 1 && mask <= 0.5)
	{
		float sum = liquid.r + liquid.g + liquid.b + liquid.a;
		float line = smoothstep(0.46, 0.54, abs(fract(sum * 8.0) - 0.5));
		base_color = mix(base_color, vec3(0.95), (1.0 - line) * 0.25);
	}
	gl_FragColor = vec4(clamp(base_color, 0.0, 1.0), 1.0);
}
