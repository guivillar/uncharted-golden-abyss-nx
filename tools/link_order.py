# link_order.py <funções> <switch.ld> <switch.specs>: põe as funções mais usadas juntas no executável
import sys
s=open('/opt/devkitpro/libnx/switch.ld').read(); m='*(.text.hot .text.hot.*)\n'; assert s.count(m)==1
s=s.replace(m,m+''.join('\t\t*(.text.%s)\n'%n.strip() for n in open(sys.argv[1]))); open(sys.argv[2],'w').write(s)
p=open('/opt/devkitpro/libnx/switch.specs').read(); o='%:getenv(DEVKITPRO /libnx/switch.ld)'; assert p.count(o)==1; open(sys.argv[3],'w').write(p.replace(o,sys.argv[2]))
