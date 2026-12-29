# spv2inc.py <view_baked.spv> <view_baked.inc>: o shader view_baked.frag, compilado, como tabela em C
import struct,sys
b=open(sys.argv[1],'rb').read(); w=struct.unpack('<%dI'%(len(b)//4),b); n=0; i=5
while i<len(w):
    if w[i]&0xffff==50 and w[i+3]>>8==0xA50000: n+=1
    i+=w[i]>>16
assert n==17,n
open(sys.argv[2],'w',newline='\n').write('static const uint32_t vk_view_baked[] = {\n'+''.join(','.join('0x%x'%x for x in w[k:k+12])+',\n' for k in range(0,len(w),12))+'};\n'); print(len(w),n)
