#pragma once
#include <cstdint>
namespace ninja_rules {
enum {P=1,N,B,R,Q,K};
inline int abs(int x){return x<0?-x:x;}
inline int sign(int x){return (x>0)-(x<0);}
struct Move {int a=-1,b=-1,prom=Q;};
struct Position {
    int b[64]{};
    int turn=1,rights=15,ep=-1,half=0;
};
inline Position initial(){
    Position p;const int row[8]={R,N,B,Q,K,B,N,R};
    for(int i=0;i<8;++i){p.b[i]=-row[i];p.b[i+8]=-P;p.b[i+48]=P;p.b[i+56]=row[i];}
    return p;
}
inline bool path(const Position& p,int a,int b){
    int x=a%8,y=a/8,ex=b%8,ey=b/8;
    const int dx=sign(ex-x),dy=sign(ey-y);
    for(x+=dx,y+=dy;x!=ex||y!=ey;x+=dx,y+=dy)if(p.b[y*8+x])return false;
    return true;
}
inline bool attacks(const Position& p,int a,int b){
    if(a==b||!p.b[a])return false;
    int x=b%8-a%8,y=b/8-a/8,t=abs(p.b[a]);
    if(t==P)return abs(x)==1&&y==-sign(p.b[a]);
    if(t==N)return abs(x)*abs(y)==2;
    if(t==K)return abs(x)<=1&&abs(y)<=1;
    if((t==B||t==Q)&&abs(x)==abs(y))return path(p,a,b);
    if((t==R||t==Q)&&(!x||!y))return path(p,a,b);
    return false;
}
inline bool attacked(const Position& p,int sq,int by){
    for(int i=0;i<64;++i)if(p.b[i]*by>0&&attacks(p,i,sq))return true;
    return false;
}
inline int king(const Position& p,int side){
    for(int i=0;i<64;++i)if(p.b[i]==side*K)return i;
    return -1;
}
inline bool check(const Position& p,int side){
    int k=king(p,side);return k<0||attacked(p,k,-side);
}
inline bool pseudo(const Position& p,Move m){
    int a=m.a,b=m.b;
    if(a<0||a>=64||b<0||b>=64||a==b)return false;
    int c=p.turn,t=p.b[a]*c;
    if(t<=0||p.b[b]*c>0||abs(p.b[b])==K)return false;
    int dx=b%8-a%8,dy=b/8-a/8;
    if(t==P){
        if(b/8==0||b/8==7)if(m.prom<N||m.prom>Q)return false;
        if(!dx&&dy==-c&&!p.b[b])return true;
        if(!dx&&dy==-2*c&&a/8==(c==1?6:1)&&!p.b[b]&&!p.b[a-8*c])return true;
        return abs(dx)==1&&dy==-c&&(p.b[b]*c<0||
               (b==p.ep&&!p.b[b]&&p.b[b+8*c]==-c*P));
    }
    if(t==K&&dy==0&&abs(dx)==2){
        int home=c==1?60:4,bit=c==1?1:4;
        if(a!=home||check(p,c))return false;
        if(dx==2){
            if(!(p.rights&bit)||p.b[home+3]!=c*R||p.b[home+1]||p.b[home+2])return false;
        }else{
            if(!(p.rights&(bit*2))||p.b[home-4]!=c*R||p.b[home-1]||p.b[home-2]||p.b[home-3])return false;
        }
        Position step=p;step.b[a]=0;step.b[a+sign(dx)]=c*K;
        return !check(step,c);
    }
    return attacks(p,a,b);
}
inline void revoke(Position& p,int i){
    if(i==63)p.rights&=~1;if(i==56)p.rights&=~2;
    if(i==7)p.rights&=~4;if(i==0)p.rights&=~8;
}
inline Position apply(Position p,Move m){
    int a=m.a,b=m.b,c=p.turn,t=abs(p.b[a]),captured=p.b[b];
    p.half=(t==P||captured)?0:p.half+1;
    if(t==P&&b==p.ep&&!captured&&a%8!=b%8)p.b[b+8*c]=0;
    p.ep=-1;
    if(t==P&&abs(a-b)==16)p.ep=(a+b)/2;
    if(t==K){
        p.rights&=c==1?~3:~12;
        if(b-a==2){p.b[a+1]=c*R;p.b[a+3]=0;}
        if(a-b==2){p.b[a-1]=c*R;p.b[a-4]=0;}
    }
    revoke(p,a);revoke(p,b);
    p.b[b]=p.b[a];p.b[a]=0;
    if(t==P&&(b/8==0||b/8==7))p.b[b]=c*m.prom;
    p.turn=-c;return p;
}
inline bool legal(const Position& p,Move m){
    return pseudo(p,m)&&!check(apply(p,m),p.turn);
}
struct Moves {Move m[256];int n=0;};
inline Moves moves(const Position& p){
    Moves out;
    for(int a=0;a<64;++a)if(p.b[a]*p.turn>0)
        for(int b=0;b<64;++b)if(legal(p,{a,b,Q})){
            out.m[out.n++]={a,b,Q};
            if(abs(p.b[a])==P&&(b/8==0||b/8==7))
                for(int t=N;t<=R;++t)out.m[out.n++]={a,b,t};
        }
    return out;
}
inline bool insufficient(const Position& p){
    int minor=0,bishops=0,parity=-1;
    for(int i=0;i<64;++i){
        int t=abs(p.b[i]);
        if(t==P||t==R||t==Q)return false;
        if(t==N)++minor;
        if(t==B){++minor;++bishops;int v=(i/8+i%8)%2;if(parity<0)parity=v;else if(parity!=v)parity=2;}
    }
    return minor<=1||(minor==bishops&&parity<2);
}
inline uint64_t hash(const Position& p){
    uint64_t h=14695981039346656037ull;
    for(int i:p.b)h=(h^uint64_t(i+6))*1099511628211ull;
    h=(h^uint64_t(p.turn+1))*1099511628211ull;
    h=(h^uint64_t(p.rights))*1099511628211ull;
    // En passant matters for repetition only when an actual legal capture exists.
    int ep=-1;
    if(p.ep>=0)for(int a=0;a<64;++a)
        if(p.b[a]==p.turn*P&&a%8!=p.ep%8&&legal(p,{a,p.ep,Q})){ep=p.ep;break;}
    return (h^uint64_t(ep+1))*1099511628211ull;
}
inline int evaluate(const Position& p){
    const int val[]={0,100,320,330,500,900,0};int score=0;
    for(int i=0;i<64;++i)if(p.b[i]){
        int t=abs(p.b[i]),c=sign(p.b[i]),x=i%8,y=i/8;
        int center=14-abs(2*x-7)-abs(2*y-7);
        int advance=c==1?6-y:y-1;
        score+=c*(val[t]+(t==P?advance*8+center*2:t==N||t==B?center*4:t==K?-center:0));
    }
    return score*p.turn;
}
inline int search(const Position& p,int depth,int alpha,int beta,int ply){
    auto list=moves(p);
    if(!list.n)return check(p,p.turn)?-30000+ply:0;
    if(insufficient(p)||p.half>=100)return 0;
    if(!depth)return evaluate(p);
    for(int i=0;i<list.n;++i){
        int v=-search(apply(p,list.m[i]),depth-1,-beta,-alpha,ply+1);
        if(v>=beta)return v;if(v>alpha)alpha=v;
    }
    return alpha;
}
inline Move computer(const Position& p){
    auto list=moves(p);Move best;int score=-32000;
    for(int i=0;i<list.n;++i){
        int v=-search(apply(p,list.m[i]),1,-32000,-score,1);
        if(v>score){score=v;best=list.m[i];}
    }
    return best;
}
}
