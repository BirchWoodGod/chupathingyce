/*
RASTERIZER_VITA_CUSTOM_PROGRAMS.H

(port) The Vita's twins of the desktop's custom fragment programs
(rasterizer_xbox_transparent_geometry.c): Halo 2's passes that the
register combiners cannot draw, as Cg for the GXM device. Each is the body
of a fragment program: the device (d3d8_gxm.c custom_fragment_source)
wraps it in what every Direct3D draw's program has - the vertex program's
varyings xD0, xD1, xT0..xT3 and xFog (nv2a_psh_cg.c), the stages' maps
tex0..tex3 (2D), texture_scale[4] (the device's second uniform buffer:
1 for a swizzled map) - and h2u[] at BUFFER[0]: h2u[0] the viewport in the
target's pixels, h2u[1..] the caller's values, as the desktop's GLSL has
them. The arithmetic is the GLSL's, line for line, in float (the noises'
sharpenings square a difference three times: half precision would band).
Their programs are in shaders.pak (vita_shader_pack.py): the Vita compiles
nothing that is not.
Included by rasterizer_xbox_transparent_geometry.c.
*/

#ifndef __RASTERIZER_VITA_CUSTOM_PROGRAMS_H
#define __RASTERIZER_VITA_CUSTOM_PROGRAMS_H

/* h2_plasma_fragment_source's (plasma_alpha: the needler's core, the plasma
rifle's and pistol's currents, the flywheels' lightning and static) */
static char const vita_h2_plasma_body[] =
	"\tfloat4 t1 = tex2D(tex0, xT0.xy * texture_scale[0].xy);\n"
	"\tfloat4 t2 = tex2D(tex1, xT1.xy * texture_scale[1].xy);\n"
	"\tfloat4 t3 = tex2D(tex2, xT2.xy * texture_scale[2].xy);\n"
	"\tfloat r0a = clamp(t2.b - (t1.b - 0.5), -1.0, 1.0);\n"
	"\tfloat r0b = clamp(t1.b - (t2.b - 0.5), -1.0, 1.0);\n"
	"\tfloat basic = clamp(4.0 * (r0a < 0.5 ? r0a * r0a : r0b * r0b), -1.0, 1.0);\n"
	"\tfloat e = 2.0 * saturate(basic) - 1.0;\n"
	"\tfloat s1 = basic < 0.5 ? 0.0 : e * e;\n"
	"\tfloat3 r1 = clamp(s1 * h2u[1].rgb + (1.0 - s1) * h2u[2].rgb, -1.0, 1.0);\n"
	"\te = 2.0 * s1 - 1.0;\n"
	"\tfloat s2 = s1 < 0.5 ? 0.0 : e * e;\n"
	"\te = 2.0 * s2 - 1.0;\n"
	"\tfloat s3 = s2 < 0.5 ? 0.0 : e * e;\n"
	"\tfloat d0a = h2u[4].y;\n"
	"\tfloat d1 = (1.0 - d0a) * (1.0 - d0a);\n"
	"\td1 *= d1;\n"
	"\td0a = d0a * (1.0 - h2u[4].x) + (1.0 - d1) * h2u[4].x;\n"
	"\tfloat3 c = saturate(r1 * basic + s3 * h2u[3].rgb);\n"
	"\tfloat a = saturate(d0a * t3.a);\n"
	"\tif (h2u[4].z > 3.5) return float4(t3.a, t3.a, t3.a, 1.0);\n"
	"\tif (h2u[4].z > 2.5) return float4(s3, s3, s3, 1.0);\n"
	"\tif (h2u[4].z > 1.5) return float4(basic, basic, basic, 1.0);\n"
	"\tif (h2u[4].z > 0.5) return float4(t1.b, t1.b, t1.b, 1.0);\n"
	"\treturn float4(c * a, 0.0);\n";

/* h2_plasma_mask_offset_fragment_source's (plasma_mask_offset: the energy
sword's blade, the Jackal shield, the Spectre's window shield) */
static char const vita_h2_plasma_mask_offset_body[] =
	"\tfloat4 t0 = tex2D(tex0, xT0.xy * texture_scale[0].xy);\n"
	"\tfloat4 t1 = tex2D(tex1, xT1.xy * texture_scale[1].xy);\n"
	"\tfloat4 t2 = tex2D(tex2, xT2.xy * texture_scale[2].xy);\n"
	"\tfloat4 t3 = tex2D(tex3, xT3.xy * texture_scale[3].xy);\n"
	"\tfloat f1 = h2u[3].x, f2 = h2u[3].y;\n"
	"\tfloat v = (1.0 - f1) * t2.a + f1 * t0.a;\n"
	"\tfloat3 r0 = float3(v, v, v);\n"
	"\tfloat r0a = (1.0 - f2) * 0.5 + f2 * t1.a;\n"
	"\tr0 = float3(t3.a * 0.5, t3.a * 0.5, t3.a * 0.5) + (1.0 - t3.a) * r0;\n"
	"\tr0a = t3.a * 0.5 + (1.0 - t3.a) * r0a;\n"
	"\tfloat3 n0 = clamp(r0 - (r0a - 0.5), -1.0, 1.0);\n"
	"\tfloat n0a = clamp(r0a - (r0.b - 0.5), -1.0, 1.0);\n"
	"\tfloat ua = saturate(n0a), ub = saturate(n0.b);\n"
	"\tfloat basic = clamp(4.0 * (ua < 0.5 ? ua * ua : ub * ub), -1.0, 1.0);\n"
	"\tfloat e = 2.0 * saturate(basic) - 1.0;\n"
	"\tfloat s1 = basic < 0.5 ? 0.0 : e * e;\n"
	"\tfloat3 tinted = t3.rgb * h2u[1].rgb;\n"
	"\tfloat3 glow = (1.0 - t3.a) * h2u[2].rgb;\n"
	"\tfloat dull = saturate(s1 + s1 * (1.0 - s1));\n"
	"\tfloat3 c = saturate(dull * tinted + glow) * h2u[3].z;\n"
	"\tif (h2u[3].w > 4.5) return float4(t3.rgb, 1.0);\n"
	"\tif (h2u[3].w > 3.5) return float4(t3.a, t3.a, t3.a, 1.0);\n"
	"\tif (h2u[3].w > 2.5) return float4(t2.a, t2.a, t2.a, 1.0);\n"
	"\tif (h2u[3].w > 1.5) return float4(basic, basic, basic, 1.0);\n"
	"\tif (h2u[3].w > 0.5) return float4(t0.a, t0.a, t0.a, 1.0);\n"
	"\treturn float4(c, 0.0);\n";

/* h2_particle_plasma_fragment_source's (particle_plasma: a particle model
of the plasma_alpha pass without its alpha map). The maps read at their
largest level (the GLSL's textureLod 0), wrapped by hand */
static char const vita_h2_particle_plasma_body[] =
	"\tfloat2 uv = xT0.xy * max(texture_scale[0].xy, float2(1.0, 1.0));\n"
	"\tfloat4 t0 = tex2Dlod(tex0, float4(frac(uv * h2u[4].x), 0.0, 0.0));\n"
	"\tfloat4 t1 = tex2Dlod(tex1, float4(frac((uv + float2(0.0, h2u[4].z)) * h2u[4].y), 0.0, 0.0));\n"
	"\tfloat n0 = min(t0.b, t0.a), n1 = min(t1.b, t1.a);\n"
	"\tfloat r0b = clamp(n0 - (n1 - 0.5), -1.0, 1.0);\n"
	"\tfloat r0a = clamp(n1 - (n0 - 0.5), -1.0, 1.0);\n"
	"\tfloat basic = clamp(4.0 * (r0a < 0.5 ? r0a * r0a : r0b * r0b), -1.0, 1.0);\n"
	"\tfloat e = 2.0 * saturate(basic) - 1.0;\n"
	"\tfloat s1 = basic < 0.5 ? 0.0 : e * e;\n"
	"\tfloat3 r1 = s1 * h2u[1].rgb + (1.0 - s1) * h2u[2].rgb;\n"
	"\te = 2.0 * s1 - 1.0;\n"
	"\tfloat s2 = s1 < 0.5 ? 0.0 : e * e;\n"
	"\te = 2.0 * s2 - 1.0;\n"
	"\tfloat s3 = s2 < 0.5 ? 0.0 : e * e;\n"
	"\tfloat3 c = saturate(r1 * basic + s3 * h2u[3].rgb);\n"
	"\treturn float4(saturate(basic * xD0.a) * c * xD1.rgb, 0.0);\n";

/* distortion_fragment_source's (Halo 2's distortion particles, shader flag
13: the heat haze over a plasma bolt, a shock wave's ring): the screen's
copy (tex1, rasterizer_distortion_set_texture) read again offset by the
map's normal (tex0: red and green about one half) times the distortion
scale and the sprite's alpha. wpos is the fragment's place in the target's
pixels (the device's WPOS, from the top left: the copy is the same way up,
so h2u[1].y - the GL copy's flip - is 0 here); h2u[0] the viewport */
static char const vita_h2_distortion_body[] =
	"\tfloat4 n = tex2D(tex0, xT0.xy * texture_scale[0].xy);\n"
	"\tfloat2 d = n.rg * 2.0 - 1.0;\n"
	"\tfloat a = saturate(xD1.a);\n"
	"\tfloat2 uv = (wpos.xy - h2u[0].xy) / max(h2u[0].zw, float2(1.0, 1.0));\n"
	"\tfloat2 o = d * h2u[1].x * a;\n"
	"\tif (h2u[1].y > 0.5) { uv.y = 1.0 - uv.y; o.y = -o.y; }\n"
	"\tfloat3 c = tex2D(tex1, clamp(uv + o, float2(0.002, 0.002), float2(0.998, 0.998))).rgb;\n"
	"\tfloat m = saturate(n.a * 3.0) * a;\n"
	"\tif (h2u[1].z > 2.5) return float4(n.rgb, 1.0);\n"
	"\tif (h2u[1].z > 1.5) return float4(tex2D(tex1, uv).rgb, 1.0);\n"
	"\tif (h2u[1].z > 0.5) return float4(1.0, 0.0, 0.0, 0.3 + 0.7 * m);\n"
	"\treturn float4(c, m);\n";

#endif
