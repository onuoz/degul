import sys, glob
from PIL import Image
names=sys.argv[2].split(','); cols=int(sys.argv[3]) if len(sys.argv)>3 else 6
fs=[]
for n in names: fs+=sorted(glob.glob(f'out/view-{n}.ppm')) if '-' in n else sorted(glob.glob(f'out/view-{n}-*.ppm'))
ims=[Image.open(f) for f in fs]; w,h=ims[0].size; rows=(len(ims)+cols-1)//cols
S=Image.new('RGB',(cols*w,rows*h),(30,30,40))
for k,i in enumerate(ims): S.paste(i,((k%cols)*w,(k//cols)*h))
S.save(sys.argv[1]); print(S.size)
