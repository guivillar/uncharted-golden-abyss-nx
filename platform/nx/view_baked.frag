#version 450
/* view.frag / view_depth.frag with one view's numbers as constants (the Switch build): gfx_gpu.c writes them over the
 * defaults in the module's words, and the driver folds the divisions, the modes and the swizzle away */
layout(set=2,binding=0) uniform sampler2D src;
layout(location=0) out vec4 o_c;
layout(constant_id=0) const uint OFF=0xA5000000u; layout(constant_id=1) const uint TS=0xA5000001u; layout(constant_id=2) const uint GS=0xA5000002u; layout(constant_id=3) const uint TB=0xA5000003u;
layout(constant_id=4) const uint GB=0xA5000004u; layout(constant_id=5) const uint MODE=0xA5000005u; layout(constant_id=6) const uint GW=0xA5000006u; layout(constant_id=7) const uint GH=0xA5000007u;
layout(constant_id=8) const uint Z0=0xA5000008u; layout(constant_id=9) const uint Z1=0xA5000009u; layout(constant_id=10) const uint Z2=0xA500000Au; layout(constant_id=11) const uint Z3=0xA500000Bu;
layout(constant_id=12) const uint SX=0xA500000Cu; layout(constant_id=13) const uint SY=0xA500000Du; layout(constant_id=14) const uint MX=0xA500000Eu; layout(constant_id=15) const uint MY=0xA500000Fu;
layout(constant_id=16) const uint DEPTH=0xA5000010u;
float pick(vec4 c,uint z){ return z==0u?c.x:z==1u?c.y:z==2u?c.z:z==3u?c.w:z==4u?0.0:1.0; }
vec4 swizzle(vec4 c){ return vec4(pick(c,Z0),pick(c,Z1),pick(c,Z2),pick(c,Z3)); }
/* unsigned small floats from a binary32's bits: gfx_soft.c's rounding, half up */
uint tsf(float f,uint mb){ if(!(f>0.0)) return 0u; if(f>=65504.0) return (30u<<mb)|((1u<<mb)-1u);
	uint b=floatBitsToUint(f); int be=int(b>>23)-112; if(be<=0) return uint(f*float(1u<<(14u+mb))+.5)&((1u<<mb)-1u);
	uint m=((b&0x7fffffu)+(1u<<(22u-mb)))>>(23u-mb); return (uint(be)<<mb)+m; }
float sfl(uint v,uint mb){ uint e=v>>mb,m=v&((1u<<mb)-1u); if(e==0u) return float(m)*(1.0/float(1u<<(14u+mb))); if(e==31u) return m!=0u?0.0:65504.0; return uintBitsToFloat(((e+112u)<<23)|(m<<(23u-mb))); }
float q(float f,uint mb){ return sfl(tsf(f,mb),mb); }
float s8(uint b){ int v=bitfieldExtract(int(b),0,8); return v<=-127?-1.0:float(v)/127.0; }
void main(){
	uvec2 P=uvec2(gl_FragCoord.xy), sc=uvec2(SX,SY), p=P/sc, f=P%sc; uint sub; uvec2 g;
	if(TS*TB==GS*GB){   /* the same bytes a row: no division */
		const uint row=TS*TB; uint xb=OFF%row+p.x*TB; g.y=OFF/row+p.y; if(xb>=row){ xb-=row; g.y++; } g.x=xb/GB; sub=(xb%GB)/4u;
	} else { uint b=OFF+(p.y*TS+p.x)*TB, pix=b/GB; sub=(b%GB)/4u; g=uvec2(pix%GS,pix/GS); }
	uvec2 sp=min(g/max(uvec2(MX,MY),uvec2(1u)),uvec2(GW-1u,GH-1u))*sc+f;
	vec4 c=texelFetch(src,ivec2(sp),0);
	if(DEPTH!=0u){ float m=MODE==1u?65535.0:16777215.0, qd=floor(c.r*m+.5)/m; o_c=vec4(qd,qd,qd,1.0); return; }
	if(MODE==5u||MODE==6u){ o_c=swizzle(vec4(c.r,0.0,0.0,1.0)); return; }
	if(MODE==1u){ o_c=vec4(q(c.r,6u),q(c.g,6u),q(c.b,5u),1.0); return; }
	if(MODE==2u){ float al=c.a<=0.0?0.0:c.a>=1.0?3.0:floor(c.a*3.0+.5); o_c=vec4(q(c.r,5u),q(c.g,5u),q(c.b,5u),al/3.0); return; }
	if(MODE==3u||MODE==4u){ uint w=floatBitsToUint(sub==1u?c.g:sub==2u?c.b:sub==3u?c.a:c.r);
		uvec4 b=uvec4(w,w>>8,w>>16,w>>24)&255u; o_c=swizzle(MODE==3u?vec4(b)/255.0:vec4(s8(b.x),s8(b.y),s8(b.z),s8(b.w))); return; }
	o_c=swizzle(c);
}
