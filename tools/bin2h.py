# bin2h.py <arquivo> <saída.h>
import sys
b = open(sys.argv[1], 'rb').read()
open(sys.argv[2], 'w').write('static const unsigned char prompts_png[] = {' + ','.join(map(str, b)) + '};\n')
