# Plays 5400 combinations of instrument, bowing and note; fails if any is over 25 cents off.
# Usage: python3 tuning.py ./render
import subprocess,tempfile,os,numpy as np,sys
from pitch import cents
S=os.path.join(tempfile.mkdtemp(),"o.f32");tot=0;bad=[]
R=[(55,97),(48,88),(36,77),(28,63)]
for i in range(4):
  for art in (0,1,2,10):
    for pr,vel in ((0,25),(.2,45),(.5,100),(.8,120),(1,127)):
      for pos in (0,.2,.5,.8,1):
        for n in range(R[i][0],R[i][1],3):
          subprocess.run([sys.argv[1],S,*map(str,[48000,i,art,n,vel,1.2,1.2,pr,pos,.5,0,0,0])],stderr=subprocess.DEVNULL)
          x=np.fromfile(S,"f4")[::2].astype(float)[int(.6*48000):];c=cents(x,n,48000);tot+=1
          if abs(c)>25:bad.append((i,art,pr,pos,n,round(c)))
from collections import Counter;print(sys.argv[1],len(bad),"/",tot,bad[:8],Counter((b[1],b[2],b[3]) for b in bad).most_common(4))
sys.exit(bool(bad))
