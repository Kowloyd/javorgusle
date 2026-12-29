import numpy as np
def cents(x,note,sr):
    f=440*2**((note-69)/12);n=len(x)
    if x.std()<1e-5:return 8888
    X=np.fft.rfft(x*np.hanning(n),4*n);ac=np.fft.irfft(abs(X)**2)
    P=sr/f;k=max(1,int(.12*sr/P)) if len(x)>.3*sr else 4; # late multiple peak for precision
    lo,hi=int(P/3.4),int(P*3.4)+2;y=ac[lo:hi];th=.9*y.max()
    pk=[q for q in range(1,len(y)-1) if y[q]>=th and y[q]>=y[q-1] and y[q]>=y[q+1]];j=lo+(pk[0] if pk else int(np.argmax(y)));jn=j
    for m in range(2,k+1):
        g=jn/(m-1)*m;w=max(2,int(P*.06))
        if not 2<g<n:return 9999
        a=max(1,int(g)-w);q=a+np.argmax(ac[a:a+2*w+1])
        
        if q+2>len(ac) or q<1: return 9999
        y0,y1,y2=ac[q-1:q+2];jn=q+.5*(y0-y2)/(y0-2*y1+y2+1e-20)
    return 1200*np.log2(P/(jn/k))
