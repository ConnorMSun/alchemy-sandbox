varying vec2 vST;

uniform sampler2D uLiquidTex;
uniform sampler2D uEffectTex;
uniform sampler2D uMaskTex;
uniform vec2 uTexel;
uniform float uDt;
uniform float uDiffWater;
uniform float uDiffOil;
uniform float uDiffAcid;
uniform float uDiffMana;
uniform float uReactScale;
uniform float uIgniteThreshold;
uniform vec2 uBrushPos;
uniform float uBrushRadius;
uniform int uBrushOn;
uniform int uBrushLiquid;
uniform float uBrushAmount;

void
main()
{
	float mask = texture2D(uMaskTex, vST).r;
	if(mask > 0.5)
	{
		gl_FragData[0] = vec4(0.0, 0.0, 0.0, 0.0);
		gl_FragData[1] = vec4(0.0, 0.0, 0.0, 1.0);
		return;
	}

	vec2 st_n = vST + vec2(0.0,  uTexel.y);
	vec2 st_s = vST + vec2(0.0, -uTexel.y);
	vec2 st_e = vST + vec2( uTexel.x, 0.0);
	vec2 st_w = vST + vec2(-uTexel.x, 0.0);
	vec2 st_n2 = vST + vec2(0.0,  2.0 * uTexel.y);
	vec2 st_s2 = vST + vec2(0.0, -2.0 * uTexel.y);
	vec2 st_e2 = vST + vec2( 2.0 * uTexel.x, 0.0);
	vec2 st_w2 = vST + vec2(-2.0 * uTexel.x, 0.0);

	vec4 liquid_c = texture2D(uLiquidTex, vST);
	float effect_c = texture2D(uEffectTex, vST).r;

	float mask_n = texture2D(uMaskTex, st_n).r;
	float mask_s = texture2D(uMaskTex, st_s).r;
	float mask_e = texture2D(uMaskTex, st_e).r;
	float mask_w = texture2D(uMaskTex, st_w).r;
	float mask_n2 = texture2D(uMaskTex, st_n2).r;
	float mask_s2 = texture2D(uMaskTex, st_s2).r;
	float mask_e2 = texture2D(uMaskTex, st_e2).r;
	float mask_w2 = texture2D(uMaskTex, st_w2).r;

	vec4 liquid_n = (mask_n > 0.5) ? liquid_c : texture2D(uLiquidTex, st_n);
	vec4 liquid_s = (mask_s > 0.5) ? liquid_c : texture2D(uLiquidTex, st_s);
	vec4 liquid_e = (mask_e > 0.5) ? liquid_c : texture2D(uLiquidTex, st_e);
	vec4 liquid_w = (mask_w > 0.5) ? liquid_c : texture2D(uLiquidTex, st_w);
	vec4 liquid_n2 = (mask_n2 > 0.5) ? liquid_c : texture2D(uLiquidTex, st_n2);
	vec4 liquid_s2 = (mask_s2 > 0.5) ? liquid_c : texture2D(uLiquidTex, st_s2);
	vec4 liquid_e2 = (mask_e2 > 0.5) ? liquid_c : texture2D(uLiquidTex, st_e2);
	vec4 liquid_w2 = (mask_w2 > 0.5) ? liquid_c : texture2D(uLiquidTex, st_w2);

	float effect_n = (mask_n > 0.5) ? effect_c : texture2D(uEffectTex, st_n).r;
	float effect_s = (mask_s > 0.5) ? effect_c : texture2D(uEffectTex, st_s).r;
	float effect_e = (mask_e > 0.5) ? effect_c : texture2D(uEffectTex, st_e).r;
	float effect_w = (mask_w > 0.5) ? effect_c : texture2D(uEffectTex, st_w).r;
	float effect_n2 = (mask_n2 > 0.5) ? effect_c : texture2D(uEffectTex, st_n2).r;
	float effect_s2 = (mask_s2 > 0.5) ? effect_c : texture2D(uEffectTex, st_s2).r;
	float effect_e2 = (mask_e2 > 0.5) ? effect_c : texture2D(uEffectTex, st_e2).r;
	float effect_w2 = (mask_w2 > 0.5) ? effect_c : texture2D(uEffectTex, st_w2).r;

	vec4 lap_liquid = liquid_n + liquid_s + liquid_e + liquid_w - 4.0 * liquid_c;
	vec4 lap_liquid_far = liquid_n2 + liquid_s2 + liquid_e2 + liquid_w2 - 4.0 * liquid_c;
	float lap_effect = effect_n + effect_s + effect_e + effect_w - 4.0 * effect_c;

	vec4 liquid = liquid_c;
	float effect = effect_c;

	float total_c = liquid_c.r + liquid_c.g + liquid_c.b + liquid_c.a;
	float total_n = liquid_n.r + liquid_n.g + liquid_n.b + liquid_n.a;
	float total_s = liquid_s.r + liquid_s.g + liquid_s.b + liquid_s.a;
	float total_e = liquid_e.r + liquid_e.g + liquid_e.b + liquid_e.a;
	float total_w = liquid_w.r + liquid_w.g + liquid_w.b + liquid_w.a;
	float empty_c = clamp(1.0 - total_c, 0.0, 1.0);
	float empty_n = clamp(1.0 - total_n, 0.0, 1.0);
	float empty_s = clamp(1.0 - total_s, 0.0, 1.0);
	float empty_e = clamp(1.0 - total_e, 0.0, 1.0);
	float empty_w = clamp(1.0 - total_w, 0.0, 1.0);
	float empty_avg = 0.25 * (empty_n + empty_s + empty_e + empty_w);
	float fill_boost = 1.0 + 2.1 * empty_avg + 1.2 * empty_c;
	float water_local = 0.40 * liquid_c.r + 0.15 * (liquid_n.r + liquid_s.r + liquid_e.r + liquid_w.r);
	float acid_local = 0.40 * liquid_c.b + 0.15 * (liquid_n.b + liquid_s.b + liquid_e.b + liquid_w.b);
	float water_conc_boost = clamp(1.0 + 1.60 * water_local, 1.0, 2.80);
	float acid_conc_boost = clamp(1.0 + 1.45 * acid_local, 1.0, 2.60);

	float oil_presence = clamp(liquid_c.g + 0.55 * (0.25 * (liquid_n.g + liquid_s.g + liquid_e.g + liquid_w.g)) + 0.30 * (0.25 * (liquid_n2.g + liquid_s2.g + liquid_e2.g + liquid_w2.g)), 0.0, 1.0);
	float water_presence = clamp(liquid_c.r + 0.55 * (0.25 * (liquid_n.r + liquid_s.r + liquid_e.r + liquid_w.r)) + 0.30 * (0.25 * (liquid_n2.r + liquid_s2.r + liquid_e2.r + liquid_w2.r)), 0.0, 1.0);
	float water_diff_scale = 0.15 + 0.85 * (1.0 - oil_presence);
	float oil_diff_scale = 0.15 + 0.85 * (1.0 - water_presence);

	liquid.r += uDt * uDiffWater * water_diff_scale * water_conc_boost * (lap_liquid.r * fill_boost + 0.48 * lap_liquid_far.r);
	liquid.g += uDt * uDiffOil * oil_diff_scale * lap_liquid.g;
	liquid.b += uDt * uDiffAcid * acid_conc_boost * (lap_liquid.b * fill_boost + 0.48 * lap_liquid_far.b);
	liquid.a += uDt * uDiffMana  * lap_liquid.a;
	effect += uDt * 0.55 * lap_effect;

	float water_near = 0.25 * (liquid_n.r + liquid_s.r + liquid_e.r + liquid_w.r);
	float water_far = 0.25 * (liquid_n2.r + liquid_s2.r + liquid_e2.r + liquid_w2.r);
	float cooling_zone = clamp(liquid.r + 0.45 * water_near + 0.20 * water_far, 0.0, 1.0);
	float heat_present = max(effect - 0.02, 0.0);
	float cooling_rate = cooling_zone * (0.35 + 1.75 * heat_present) * uDt;
	float cooled_heat = min(heat_present, cooling_rate);
	effect -= cooled_heat;
	liquid.r -= cooled_heat * 0.70;

	float wo_overlap = min(liquid.r, liquid.g);
	float demix = min(wo_overlap, wo_overlap * (1.60 + 2.00 * empty_avg) * uDt);
	float water_bias = 0.5 + 0.5 * clamp((liquid.r + 0.35 * water_presence) - (liquid.g + 0.35 * oil_presence), -1.0, 1.0);
	liquid.r = liquid.r - demix + 2.0 * demix * water_bias;
	liquid.g = liquid.g - demix + 2.0 * demix * (1.0 - water_bias);

	float water_contact = clamp(liquid.r + 0.50 * water_near + 0.25 * water_far, 0.0, 1.0);
	float react_aw = min(liquid.b, water_contact * uReactScale * 1.10 * uDt);
	liquid.b -= react_aw;
	liquid.r += react_aw * 0.98;

	float near_heat = max(max(effect_n, effect_s), max(effect_e, effect_w));
	float far_heat = max(max(effect_n2, effect_s2), max(effect_e2, effect_w2));
	float ignition_heat = max(effect, max(near_heat * 0.95, far_heat * 0.90));
	float ignite_gate = max(ignition_heat - uIgniteThreshold, 0.0);
	float react_oh = min(liquid.g, ignite_gate * uReactScale * 1.45 * uDt);
	liquid.g -= react_oh;
	float oil_near = 0.25 * (liquid_n.g + liquid_s.g + liquid_e.g + liquid_w.g);
	float oil_far = 0.25 * (liquid_n2.g + liquid_s2.g + liquid_e2.g + liquid_w2.g);
	effect += react_oh * 4.20;
	effect += react_oh * ignite_gate * 2.20;
	effect += react_oh * (oil_near * 1.50 + oil_far * 0.80);

	float wm_overlap_c = min(liquid.r, liquid.a);
	float wm_overlap_near = 0.25 * (
		min(liquid_n.r, liquid_n.a) +
		min(liquid_s.r, liquid_s.a) +
		min(liquid_e.r, liquid_e.a) +
		min(liquid_w.r, liquid_w.a)
	);
	float wm_overlap_far = 0.25 * (
		min(liquid_n2.r, liquid_n2.a) +
		min(liquid_s2.r, liquid_s2.a) +
		min(liquid_e2.r, liquid_e2.a) +
		min(liquid_w2.r, liquid_w2.a)
	);
	float wm_mana_near = 0.25 * (liquid_n.a + liquid_s.a + liquid_e.a + liquid_w.a);
	float wm_mana_far = 0.25 * (liquid_n2.a + liquid_s2.a + liquid_e2.a + liquid_w2.a);
	float wm_cascade_drive = wm_overlap_c + 0.60 * wm_overlap_near + 0.20 * wm_overlap_far;
	float wm_fuel_drive = liquid.a + 0.35 * wm_mana_near + 0.10 * wm_mana_far;
	float react_wm = min(liquid.r, min(wm_cascade_drive, wm_fuel_drive) * uReactScale * 0.90 * uDt);
	liquid.a -= react_wm * 0.20;

	float react_ma = min(liquid.a, liquid.b) * uReactScale * 0.38 * uDt;
	liquid.a -= react_ma * 0.65;
	effect += react_ma * 2.10;

	if(uBrushOn == 1)
	{
		float dist = distance(vST, uBrushPos);
		if(dist < uBrushRadius)
		{
			float falloff = 1.0 - smoothstep(0.0, uBrushRadius, dist);
			float amount = uBrushAmount * falloff * uDt * 55.0;
			if(uBrushLiquid == 0) liquid.r += amount;
			if(uBrushLiquid == 1) liquid.g += amount;
			if(uBrushLiquid == 2) liquid.b += amount;
			if(uBrushLiquid == 3) liquid.a += amount;
		}
	}

	effect -= uDt * 0.03 * effect;
	liquid = clamp(liquid, 0.0, 1.0);
	effect = clamp(effect, 0.0, 1.0);
	gl_FragData[0] = clamp(liquid, 0.0, 1.0);
	gl_FragData[1] = vec4(clamp(effect, 0.0, 1.0), 0.0, 0.0, 1.0);
}
